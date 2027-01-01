import { Component, OnInit, OnDestroy, ViewChild, ElementRef } from '@angular/core';
import { Subscription } from 'rxjs';
import { HttpClient } from '@angular/common/http';
import { HttpsvcService } from '../../common/httpsvc.service';
import { DataStoreService } from '../../common/datastore.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';
import { environment } from '../../environments/environment';
import { apiBase } from '../../common/httpsvc.service';

import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-log-viewer',
  template: `
    <div class="page">
      <h3>{{ 'nav.logs' | t }}</h3>

      <!-- Per-service log level (mirrors cloud-ui). "lwm2m" is implicit —
           client on the device. -->
      <h4 *ngIf="!esp32">{{ 'log.level' | t }}</h4>
      <div class="form-grid" *ngIf="!esp32">
        <clr-select-container *ngIf="!esp32">
          <label>{{ 'log.all' | t }}</label>
          <select clrSelect [disabled]="!isAdmin"
                  [ngModel]="logLevel" (ngModelChange)="setLevel('log.level', $event)">
            <option *ngFor="let l of levels" [value]="l">{{ l }}</option>
          </select>
          <clr-control-helper>{{ 'log.globalHelp' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="log.level"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container *ngIf="!esp32">
          <label>httpd</label>
          <select clrSelect [disabled]="!isAdmin"
                  [ngModel]="logLevelHttpd" (ngModelChange)="setLevel('log.level.httpd', $event)">
            <option *ngFor="let l of daemonLevels" [value]="l">{{ l }}</option>
          </select>
          <clr-control-helper *dsDebug><app-ds-hint key="log.level.httpd"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container *ngIf="!esp32">
          <label>lwm2m</label>
          <select clrSelect [disabled]="!isAdmin"
                  [ngModel]="logLevelLwm2m" (ngModelChange)="setLevel('log.level.lwm2m', $event)">
            <option *ngFor="let l of daemonLevels" [value]="l">{{ l }}</option>
          </select>
          <clr-control-helper *dsDebug><app-ds-hint key="log.level.lwm2m"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container *ngIf="!esp32">
          <label>vpn</label>
          <select clrSelect [disabled]="!isAdmin"
                  [ngModel]="logLevelVpn" (ngModelChange)="setLevel('log.level.vpn', $event)">
            <option *ngFor="let l of daemonLevels" [value]="l">{{ l }}</option>
          </select>
          <clr-control-helper *dsDebug><app-ds-hint key="log.level.vpn"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container>
          <label>dtls</label>
          <select clrSelect [disabled]="!isAdmin"
                  [ngModel]="logLevelDtls" (ngModelChange)="setLevel('log.level.dtls', $event)">
            <option *ngFor="let l of daemonLevels" [value]="l">{{ l }}</option>
          </select>
          <clr-control-helper *dsDebug><app-ds-hint key="log.level.dtls"></app-ds-hint></clr-control-helper>
        </clr-select-container>
      </div>

      <!-- Counters: why it failed and how often, for diagnosing without a log. -->
      <ng-container *ngIf="esp32">
        <h4 style="margin-top:8px;">{{ 'log.diag' | t }} <app-ds-hint *dsDebug key="iot.stats"></app-ds-hint></h4>
        <clr-datagrid class="diag">
          <clr-dg-column>{{ 'log.counter' | t }}</clr-dg-column>
          <clr-dg-column>{{ 'common.value' | t }}</clr-dg-column>
          <clr-dg-placeholder>{{ 'log.noCounters' | t }}</clr-dg-placeholder>
          <clr-dg-row *clrDgItems="let c of counters">
            <clr-dg-cell>{{ c.name }}</clr-dg-cell>
            <clr-dg-cell>{{ c.value }}</clr-dg-cell>
          </clr-dg-row>
          <clr-dg-footer>{{ 'log.entries' | t: { n: counters.length } }}</clr-dg-footer>
        </clr-datagrid>
      </ng-container>

      <!-- Log output -->
      <h4 style="margin-top:28px;">{{ 'log.output' | t }}</h4>
      <div class="log-toolbar">
        <button class="btn btn-sm" (click)="refresh()">{{ 'top.refresh' | t }}</button>
        <button class="btn btn-sm" (click)="exportLog()" [disabled]="!logText">{{ 'log.export' | t }}</button>
        <button class="btn btn-sm" (click)="clearLog()" [disabled]="!logText">{{ 'common.clear' | t }}</button>
        <label class="auto-refresh">
          <input type="checkbox" [checked]="autoRefresh" (change)="toggleAuto()" />
          {{ 'log.auto' | t }}
        </label>
      </div>
      <textarea #ta class="log-textarea" readonly
                [value]="logText"
                [placeholder]="'log.empty' | t"></textarea>
    </div>
  `,
  styles: [`
    .page { padding: 16px 24px; display: flex; flex-direction: column; height: calc(100vh / var(--ui-zoom, 1) - 150px); }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 12px 0; }
    h4 { font-size: 13px; font-weight: 600; color: #555; margin: 0 0 10px 0; }
    .log-toolbar { display: flex; align-items: center; gap: 12px; margin-bottom: 8px; }
    .btn-sm { background: #1a5276; border: none; color: #fff; padding: 3px 10px; border-radius: 3px; cursor: pointer; font-size: 11px; }
    .btn-sm:hover { opacity: 0.8; }
    .auto-refresh { font-size: 12px; color: #9e9e9e; display: flex; align-items: center; gap: 4px; cursor: pointer; margin-inline-start: auto; }
    .log-textarea {
      flex: 1; width: 100%; background: #0d1117; color: #c9d1d9; border: 1px solid #1a5276;
      border-radius: 4px; padding: 12px; font-family: 'SF Mono', 'Monaco', 'Menlo', monospace;
      font-size: 12px; line-height: 1.5; resize: none; overflow-y: scroll;
      white-space: pre; tab-size: 2; min-height: 240px;
    }
    .diag { margin-bottom: 20px; max-height: 320px; }
    .log-textarea:focus { outline: none; border-color: #2e7d32; }
  `]
})
export class LogViewerComponent implements OnInit, OnDestroy {
  @ViewChild('ta') ta!: ElementRef<HTMLTextAreaElement>;
  logText = '';
  autoRefresh = true;

  // Per-service levels (device daemons). "" = inherit global.
  logLevel = 'INFO';
  logLevelHttpd = '';
  logLevelLwm2m = '';
  logLevelVpn = '';
  logLevelDtls = '';
  levels = ['DEBUG', 'INFO', 'WARNING', 'ERROR'];
  daemonLevels: string[] = ['', 'DEBUG', 'INFO', 'WARNING', 'ERROR'];

  private sub = new Subscription();
  private api = apiBase();

  /// ESP32 build: no per-daemon levels; counters instead.
  readonly esp32 = environment.device === 'esp32';
  counters: { name: string; value: string | number }[] = [];

  get isAdmin(): boolean { return this.session.canEdit; }

  constructor(private http: HttpClient, private httpSvc: HttpsvcService,
              private ds: DataStoreService,
              private session: SessionService, private toast: ToastService, private i18n: I18nService) {}

  /// Levels paint instantly from the prefetched cache; the log text refreshes
  /// whenever the shared /status long-poll pushes a log.version bump. No
  /// per-page long-poll (worker starvation fix).
  ngOnInit(): void {
    this.applyLevels(this.ds.snapshot());
    if (this.esp32) {
      this.sub.add(this.ds.observeStatus().subscribe((s) => {
        try {
          const o = JSON.parse(s.diag?.stats || '{}');
          this.counters = Object.keys(o).sort().map(k => ({ name: k, value: o[k] }));
        } catch { this.counters = []; }
      }));
    }
    this.refresh();
    this.sub.add(this.ds.observe('log.version').subscribe(() => {
      if (this.autoRefresh) this.fetchAndShow();
    }));
  }

  setLevel(key: string, level: string): void {
    this.httpSvc.dbSet([{ key, value: level }]).subscribe({
      next: (r) => {
        if (r.ok) {
          if (key === 'log.level') this.logLevel = level;
          else if (key === 'log.level.httpd') this.logLevelHttpd = level;
          else if (key === 'log.level.lwm2m') this.logLevelLwm2m = level;
          else if (key === 'log.level.vpn') this.logLevelVpn = level;
          else if (key === 'log.level.dtls') this.logLevelDtls = level;
          this.toast.success(this.i18n.text('log.keySet', { key: key, level: level || this.i18n.text('log.inherited') }));
        } else { this.toast.error(r.err || this.i18n.text('log.setFailed')); }
      },
      error: () => this.toast.error(this.i18n.text('log.setFailed'))
    });
  }

  private pickLevel(v: unknown): string {
    const s = (v as string || '').toUpperCase();
    return this.daemonLevels.includes(s) ? s : '';
  }

  /// Apply log levels from a flat ds-key record (the DataStore snapshot).
  private applyLevels(d: Record<string, unknown>): void {
    const g = (d['log.level'] as string || 'INFO').toUpperCase();
    if (this.levels.includes(g)) this.logLevel = g;
    this.logLevelHttpd = this.pickLevel(d['log.level.httpd']);
    this.logLevelLwm2m = this.pickLevel(d['log.level.lwm2m']);
    this.logLevelVpn = this.pickLevel(d['log.level.vpn']);
    this.logLevelDtls = this.pickLevel(d['log.level.dtls']);
  }

  refresh(): void { this.fetchAndShow(); }
  toggleAuto(): void { this.autoRefresh = !this.autoRefresh; }

  /// Download the current log text as a timestamped .txt file (client-side).
  exportLog(): void {
    const blob = new Blob([this.logText], { type: 'text/plain;charset=utf-8' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `iot-log-${new Date().toISOString().replace(/[:.]/g, '-')}.txt`;
    a.click();
    URL.revokeObjectURL(url);
  }

  /// Clear the textarea view. The next refresh / auto-poll repopulates it.
  clearLog(): void { this.logText = ''; }

  private fetchAndShow(): void {
    this.http.get(`${this.api}/api/v1/log`, { responseType: 'text', withCredentials: true })
      .subscribe({ next: (text) => { this.logText = text; this.scrollBottom(); } });
  }

  private scrollBottom(): void {
    setTimeout(() => {
      const el = this.ta?.nativeElement;
      if (el) el.scrollTop = el.scrollHeight;
    }, 50);
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }
}
