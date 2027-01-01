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
  label: TextKey;
  size: number;
  share: number;   // percent of the flash
  start: number;   // percent of the circle before it
}

import { TextKey } from '../../common/i18n/en';
import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-storage',
  template: `
    <div class="page">
    <h3>{{ 'nav.system' | t }}</h3>
    <p class="note" *ngIf="loading && !partitions.length">
      <span class="spinner spinner-inline"></span> {{ 'common.loading' | t }}
    </p>
    <div *ngIf="failed && !partitions.length">
      <p class="note">{{ 'common.noDevice' | t }}</p>
      <button type="button" class="btn btn-sm" (click)="retry()">{{ 'common.retry' | t }}</button>
    </div>
    <ng-container *ngIf="partitions.length">
      <h4>{{ 'sys.partitions' | t }}</h4>
      <div class="chart">
        <svg viewBox="0 0 42 42" role="img" [attr.aria-label]="summary">
          <circle *ngFor="let s of slices" [class]="'slice ' + s.key"
                  cx="21" cy="21" r="15.915" pathLength="100"
                  [attr.stroke-dasharray]="dash(s)"
                  [attr.stroke-dashoffset]="25 - s.start">
            <title>{{ s.label | t }}: {{ text(s.size) }} ({{ s.share | number:'1.0-0' }}%)</title>
          </circle>
          <text x="21" y="21" class="total">{{ text(flash) }}</text>
          <text x="21" y="25.5" class="unit">{{ 'sys.flash' | t }}</text>
        </svg>
        <ul>
          <li *ngFor="let s of slices">
            <span class="key" [class]="'key ' + s.key"></span>
            {{ s.label | t }} — {{ text(s.size) }} ({{ s.share | number:'1.0-0' }}%)
          </li>
        </ul>
      </div>

      <h4>{{ 'sys.used' | t }}</h4>
      <clr-datagrid>
        <clr-dg-column>{{ 'sys.partition' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'sys.contents' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'sys.size' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'sys.usedCol' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'sys.usage' | t }}</clr-dg-column>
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
            <ng-template #unknown>{{ (fixed(p) ? 'sys.area' : 'sys.notKnown') | t }}</ng-template>
          </clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>{{ 'sys.count' | t: { n: partitions.length } }}</clr-dg-footer>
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
    .key { display: inline-block; width: 10px; height: 10px; margin-inline-end: 8px; border-radius: 2px; }
    .track { display: inline-block; width: 120px; height: 8px; margin-inline-end: 8px;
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

  constructor(private ds: DataStoreService, private i18n: I18nService) {}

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
    const state = this.i18n.text(p.running ? 'sys.running' : 'sys.previous');
    if (p.group === 'firmware') {
      if (p.used === 0) return this.i18n.text('sys.empty');
      return this.i18n.text('sys.firmwareIn', { version: p.version || '', state }).replace('  ', ' ');
    }
    if (p.group === 'web') return this.i18n.text(p.running ? 'sys.webRunning' : 'sys.webSpare');
    const known: { [name: string]: string } = {
      nvs: this.i18n.text('sys.nvs'),
      phy_init: this.i18n.text('sys.phy'),
      otadata: this.i18n.text('sys.otadata'),
      config: this.i18n.text('sys.config'),
    };
    return known[p.name] || this.i18n.text('nav.system');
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
      { key: 'firmware', label: 'sys.firmware' as const, size: firmware },
      { key: 'web', label: 'sys.web' as const, size: web },
      { key: 'system', label: 'sys.system' as const, size: system },
      { key: 'free', label: 'sys.free' as const, size: Math.max(0, flash - firmware - web - system) },
    ].filter(s => s.size > 0).map(s => {
      const slice = { ...s, share: 100 * s.size / flash, start };
      start += slice.share;
      return slice;
    });
    this.summary = this.slices.map(s => `${this.i18n.text(s.label)} ${this.text(s.size)}`).join(', ');
  }
}
