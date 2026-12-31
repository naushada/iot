import { Component, OnDestroy, OnInit } from '@angular/core';
import { Subscription } from 'rxjs';
import { DataStoreService } from '../../common/datastore.service';

/// Flash partitions on the System page (ESP32-S3): a donut of how the flash is
/// divided, and a row per partition with how full it is.
interface Partition {
  name: string;
  group: 'firmware' | 'web' | 'system';
  offset: number;
  size: number;
  used?: number;
  running: boolean;
  version?: string;
}

interface Slice {
  key: string;
  label: string;
  size: number;
  share: number;   // percent of the flash
  start: number;   // percent of the circle before it
}

@Component({
  selector: 'app-storage',
  template: `
    <div class="page">
    <h3>System</h3>
    <p class="note" *ngIf="loading && !partitions.length">
      <span class="spinner spinner-inline"></span> Loading…
    </p>
    <div *ngIf="failed && !partitions.length">
      <p class="note">The device did not answer.</p>
      <button type="button" class="btn btn-sm" (click)="retry()">Retry</button>
    </div>
    <ng-container *ngIf="partitions.length">
      <h4>Flash partitions</h4>
      <div class="chart">
        <svg viewBox="0 0 42 42" role="img" [attr.aria-label]="summary">
          <circle *ngFor="let s of slices" [class]="'slice ' + s.key"
                  cx="21" cy="21" r="15.915" pathLength="100"
                  [attr.stroke-dasharray]="dash(s)"
                  [attr.stroke-dashoffset]="25 - s.start">
            <title>{{ s.label }}: {{ text(s.size) }} ({{ s.share | number:'1.0-0' }}%)</title>
          </circle>
          <text x="21" y="21" class="total">{{ text(flash) }}</text>
          <text x="21" y="25.5" class="unit">flash</text>
        </svg>
        <ul>
          <li *ngFor="let s of slices">
            <span class="key" [class]="'key ' + s.key"></span>
            {{ s.label }} — {{ text(s.size) }} ({{ s.share | number:'1.0-0' }}%)
          </li>
        </ul>
      </div>

      <h4>Utilised space</h4>
      <clr-datagrid>
        <clr-dg-column>Partition</clr-dg-column>
        <clr-dg-column>Contents</clr-dg-column>
        <clr-dg-column>Size</clr-dg-column>
        <clr-dg-column>Used</clr-dg-column>
        <clr-dg-column>Usage</clr-dg-column>
        <clr-dg-row *clrDgItems="let p of partitions">
          <clr-dg-cell>{{ p.name }}</clr-dg-cell>
          <clr-dg-cell>{{ contents(p) }}</clr-dg-cell>
          <clr-dg-cell>{{ text(p.size) }}</clr-dg-cell>
          <clr-dg-cell>{{ p.used === undefined ? '—' : text(p.used) }}</clr-dg-cell>
          <clr-dg-cell>
            <ng-container *ngIf="p.used !== undefined; else unknown">
              <span class="track"><span class="fill" [style.width.%]="percent(p)"></span></span>
              {{ percent(p) | number:'1.0-0' }}%
            </ng-container>
            <ng-template #unknown>{{ fixed(p) ? 'system area' : 'not known' }}</ng-template>
          </clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>{{ partitions.length }} partitions</clr-dg-footer>
      </clr-datagrid>
    </ng-container>
    </div>
  `,
  styles: [`
    :host { display: block;
            --firmware: #257de0; --web: #f47230; --system: #00b894; --free: #d9d9d9; }
    :host-context(body.dark-theme) { --firmware: #338ced; --web: #e76624; --system: #00a888; --free: #4a4a4a; }
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 20px 0; }
    .note { color: #888; }
    .chart { display: flex; flex-wrap: wrap; align-items: center; gap: 24px; margin: 12px 0; }
    svg { width: 180px; height: 180px; }
    .slice { fill: none; stroke-width: 6; }
    .slice.firmware { stroke: var(--firmware); } .key.firmware { background: var(--firmware); }
    .slice.web { stroke: var(--web); } .key.web { background: var(--web); }
    .slice.system { stroke: var(--system); } .key.system { background: var(--system); }
    .slice.free { stroke: var(--free); } .key.free { background: var(--free); }
    text { text-anchor: middle; fill: currentColor; }
    .total { font-size: 4.5px; font-weight: 600; }
    .unit { font-size: 3px; }
    ul { list-style: none; margin: 0; padding: 0; }
    li { margin: 4px 0; }
    .key { display: inline-block; width: 10px; height: 10px; margin-right: 8px; border-radius: 2px; }
    .track { display: inline-block; width: 120px; height: 8px; margin-right: 8px;
             background: var(--free); border-radius: 4px; overflow: hidden; }
    .fill { display: block; height: 100%; background: var(--firmware); border-radius: 0 4px 4px 0; }
  `]
})
export class StorageComponent implements OnInit, OnDestroy {
  flash = 0;
  partitions: Partition[] = [];
  slices: Slice[] = [];
  summary = '';

  loading = false;
  failed = false;
  private sub?: Subscription;

  constructor(private ds: DataStoreService) {}

  ngOnInit(): void {
    this.sub = this.ds.storage.changes.subscribe((s) => {
      this.loading = s.loading;
      this.failed = s.failed;
      if (s.data) this.show(s.data.flash, s.data.partitions);
    });
    // Read once: it changes only with an update, which reloads the page.
    this.ds.storage.ensure();
  }

  ngOnDestroy(): void { this.sub?.unsubscribe(); }

  retry(): void { this.ds.storage.refresh(); }

  text(bytes: number): string {
    if (bytes >= 1024 * 1024) return `${+(bytes / 1024 / 1024).toFixed(2)} MB`;
    if (bytes >= 1024) return `${Math.round(bytes / 1024)} KB`;
    return `${bytes} B`;
  }

  percent(p: Partition): number {
    return p.size ? Math.min(100, 100 * (p.used || 0) / p.size) : 0;
  }

  /// Areas of fixed use: there is no used figure to give.
  fixed(p: Partition): boolean {
    return p.name === 'phy_init' || p.name === 'otadata';
  }

  contents(p: Partition): string {
    const state = p.running ? 'running' : 'previous';
    if (p.group === 'firmware') {
      if (p.used === 0) return 'Empty firmware slot';
      return `Firmware ${p.version || ''} (${state})`.replace('  ', ' ');
    }
    if (p.group === 'web') return `Web UI (${p.running ? 'running' : 'spare'})`;
    const known: { [name: string]: string } = {
      nvs: 'Wi-Fi and system data',
      phy_init: 'Radio calibration',
      otadata: 'Which firmware slot boots',
      config: 'Settings (shared by both slots)',
    };
    return known[p.name] || 'System';
  }

  /// The arc of one slice, with a small gap before the next.
  dash(s: Slice): string {
    const length = Math.max(0.2, s.share - 0.5);
    return `${length} ${100 - length}`;
  }

  private show(flash: number, partitions: Partition[]): void {
    if (!flash || !partitions?.length) return;
    this.flash = flash;
    this.partitions = partitions;
    const sum = (group: string) => partitions
      .filter(p => p.group === group).reduce((total, p) => total + p.size, 0);
    // Before the first partition are the bootloader and the partition table.
    const boot = Math.min(...partitions.map(p => p.offset));
    const firmware = sum('firmware');
    const web = sum('web');
    const system = sum('system') + boot;
    let start = 0;
    this.slices = [
      { key: 'firmware', label: 'Firmware', size: firmware },
      { key: 'web', label: 'Web UI', size: web },
      { key: 'system', label: 'Settings and system', size: system },
      { key: 'free', label: 'Not allocated', size: Math.max(0, flash - firmware - web - system) },
    ].filter(s => s.size > 0).map(s => {
      const slice = { ...s, share: 100 * s.size / flash, start };
      start += slice.share;
      return slice;
    });
    this.summary = this.slices.map(s => `${s.label} ${this.text(s.size)}`).join(', ');
  }
}
