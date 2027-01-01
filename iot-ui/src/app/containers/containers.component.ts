import { Component, OnInit, OnDestroy } from '@angular/core';
import { HttpsvcService } from '../../common/httpsvc.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';

/// Containers page — drive the on-device multi-container runtime shim
/// (iot-containerd). Each named container is a row in the grid (state, IP,
/// limits, per-row Run/Stop/Remove); the Add form pulls a new image into a new
/// named container. Live state comes from the container.instances JSON array
/// (one object per container) plus the in-flight pull progress, on a 2s self-poll
/// while the page is open.
///
/// Control plane is the single container.cmd.* envelope: set name + action
/// (pull|run|stop|remove) [+ pull params], then bump container.cmd.request. The
/// daemon serialises one command at a time. Admin-only (containers run as root).

interface ContainerRow {
  name: string; image: string; imageId: string; size: string;
  state: string; ip: string; gateway: string; net: string;
  mem: string; cpus: string;            // configured limits (set at pull)
  memUsage: string; cpuPct: string;     // live cgroup usage while running
  pid: number; exitCode: number | null;
  started: number; error: string;
}

import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-containers',
  template: `
    <div class="page">
      <h3>{{ 'nav.containers' | t }}</h3>

      <ng-container *ngIf="isAdmin; else noAccess">
        <!-- ── Container grid ─────────────────────────────────────────── -->
        <clr-datagrid>
          <clr-dg-column [style.width.px]="140">{{ 'rt.name' | t }}</clr-dg-column>
          <clr-dg-column>{{ 'ct.image' | t }}</clr-dg-column>
          <clr-dg-column [style.width.px]="120">{{ 'vpn.state' | t }}
            <app-ds-hint *dsDebug key="container.instances"></app-ds-hint></clr-dg-column>
          <clr-dg-column [style.width.px]="120">IP</clr-dg-column>
          <clr-dg-column [style.width.px]="80">{{ 'ct.net' | t }}</clr-dg-column>
          <clr-dg-column [style.width.px]="80">{{ 'ct.mem' | t }}</clr-dg-column>
          <clr-dg-column [style.width.px]="70">CPU</clr-dg-column>
          <clr-dg-column [style.width.px]="250">{{ 'common.actions' | t }}</clr-dg-column>

          <clr-dg-row *clrDgItems="let r of rows" [clrDgItem]="r">
            <clr-dg-cell><strong>{{ r.name }}</strong></clr-dg-cell>
            <clr-dg-cell><span class="img" [title]="r.image">{{ r.image || '—' }}</span></clr-dg-cell>
            <clr-dg-cell>
              <app-status-badge [label]="r.state" [state]="badge(r.state)"></app-status-badge>
              <div class="err" *ngIf="r.error" [title]="r.error">{{ r.error }}</div>
            </clr-dg-cell>
            <clr-dg-cell>
              <code *ngIf="r.ip">{{ r.ip }}</code>
              <span class="hint" *ngIf="!r.ip">—</span>
            </clr-dg-cell>
            <clr-dg-cell>{{ r.net || 'host' }}</clr-dg-cell>
            <clr-dg-cell [title]="r.mem ? ('ct.limit' | t: { n: r.mem }) : ('ct.noLimit' | t)">{{ r.memUsage || '—' }}</clr-dg-cell>
            <clr-dg-cell [title]="r.cpus ? ('ct.limit' | t: { n: r.cpus + ' cpu' }) : ('ct.noLimit' | t)">{{ r.cpuPct || '—' }}</clr-dg-cell>
            <clr-dg-cell>
              <button class="btn btn-sm btn-success-outline" (click)="run(r)"
                      [disabled]="!canRun(r)">{{ 'ct.run' | t }}</button>
              <button class="btn btn-sm btn-danger-outline" (click)="stop(r)"
                      [disabled]="!canStop(r)">{{ 'ct.stop' | t }}</button>
              <button class="btn btn-sm btn-outline" (click)="logs(r)"
                      [disabled]="!r.imageId">{{ 'nav.logs' | t }}</button>
              <button class="btn btn-sm btn-outline" (click)="remove(r)"
                      [disabled]="busy(r)">{{ 'common.remove' | t }}</button>
            </clr-dg-cell>
          </clr-dg-row>

          <clr-dg-placeholder>{{ 'ct.empty' | t }}</clr-dg-placeholder>

          <clr-dg-footer>
            {{ (rows.length === 1 ? 'count.container.one' : 'count.container.many') | t: { n: rows.length } }}
            <span class="hint" *ngIf="pulling"> · {{ 'ct.pullingPct' | t: { pct: pullProgress } }}
              <span *ngIf="pullDetail">— {{ pullDetail }}</span></span>
          </clr-dg-footer>
        </clr-datagrid>

        <!-- ── Add (pull a new named container) ───────────────────────── -->
        <h4>{{ 'ct.add' | t }}</h4>
        <div class="form-grid" style="align-items:end;">
          <clr-input-container>
            <label>{{ 'rt.name' | t }}</label>
            <input clrInput [(ngModel)]="newName" placeholder="web" autocomplete="off" />
            <clr-control-helper *dsDebug><app-ds-hint key="container.cmd.name"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container style="grid-column: span 2;">
            <label>{{ 'ct.imageRef' | t }}</label>
            <input clrInput [(ngModel)]="imageRef" style="width:100%;"
                   placeholder="docker.io/library/nginx:latest" />
            <clr-control-helper *dsDebug><app-ds-hint key="container.cmd.image"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <div class="btn-cell">
            <button class="btn btn-primary" (click)="pull()"
                    [disabled]="pulling || !newName || !imageRef">
              {{ (pulling ? 'ct.pulling' : 'ct.pull') | t }}
            </button>
          </div>

          <clr-select-container>
            <label>{{ 'ct.network' | t }}</label>
            <select clrSelect [(ngModel)]="netMode">
              <option value="host">{{ 'ct.host' | t }}</option>
              <option value="bridge">{{ 'ct.bridge' | t }}</option>
            </select>
            <clr-control-helper *dsDebug><app-ds-hint key="container.cmd.net"></app-ds-hint></clr-control-helper>
          </clr-select-container>
          <clr-input-container>
            <label>{{ 'ct.memLimit' | t }}</label>
            <input clrInput [(ngModel)]="limitMem" placeholder="256M" />
          </clr-input-container>
          <clr-input-container>
            <label>CPUs</label>
            <input clrInput [(ngModel)]="limitCpus" placeholder="0.5" />
          </clr-input-container>
          <div></div>

          <clr-input-container>
            <label>{{ 'ct.entrypoint' | t }} <span class="hint">{{ 'ct.override' | t }}</span></label>
            <input clrInput [(ngModel)]="entrypoint" [placeholder]="'[&quot;/entry.sh&quot;] ' + ('ct.orBlank' | t)" />
          </clr-input-container>
          <clr-input-container>
            <label>CMD <span class="hint">{{ 'ct.override' | t }}</span></label>
            <input clrInput [(ngModel)]="cmd" [placeholder]="'[&quot;-g&quot;,&quot;daemon off;&quot;] ' + ('ct.orBlank' | t)" />
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'ct.regUser' | t }} <span class="hint">({{ 'common.optional' | t }})</span></label>
            <input clrInput [(ngModel)]="regUser" autocomplete="off" />
          </clr-input-container>
          <clr-password-container>
            <label>{{ 'ct.regPass' | t }} <span class="hint">({{ 'common.optional' | t }})</span></label>
            <input clrPassword [(ngModel)]="regPass" autocomplete="new-password" />
          </clr-password-container>
        </div>
        <p class="hint" [innerHTML]="'ct.hint' | t"></p>

        <!-- ── Logs viewer (container console; last 16 KB) ──────────────── -->
        <clr-modal [(clrModalOpen)]="logsOpen" [clrModalSize]="'lg'">
          <h3 class="modal-title">{{ 'nav.logs' | t }} — {{ logsName }}</h3>
          <div class="modal-body">
            <pre class="logs">{{ logsText || ('ct.noOutput' | t) }}</pre>
          </div>
          <div class="modal-footer">
            <button class="btn btn-outline" (click)="refreshLogs()">{{ 'top.refresh' | t }}</button>
            <button class="btn btn-primary" (click)="logsOpen = false">{{ 'ct.close' | t }}</button>
          </div>
        </clr-modal>
      </ng-container>

      <ng-template #noAccess><p class="hint">{{ 'ct.noAccess' | t }}</p></ng-template>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { color: #333; margin: 0 0 16px 0; font-size: 16px; font-weight: 600; }
    h4 { color: #555; margin: 18px 0 10px 0; font-size: 13px; font-weight: 600; }
    .hint { color: #888; font-size: 12px; margin-top: 8px; font-weight: 400; }
    .err { color: #c92100; font-size: 11px; margin-top: 2px; max-width: 280px;
      overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
    .img { font-size: 12px; word-break: break-all; }
    .btn-cell { display: flex; align-items: flex-end; }
    .btn-cell .btn { white-space: nowrap; }
    .btn-sm { margin: 0 2px; }
    .logs { max-height: 50vh; overflow: auto; font-size: 11px; line-height: 1.45;
      background: #1b2a32; color: #d0e0e8; padding: 12px; border-radius: 3px;
      white-space: pre-wrap; word-break: break-word; margin: 0; }
  `]
})
export class ContainersComponent implements OnInit, OnDestroy {
  rows: ContainerRow[] = [];
  pullProgress = 0;
  pullDetail = '';

  // Add form (not overwritten by the poll so typing isn't clobbered).
  newName = '';
  imageRef = '';
  regUser = '';
  regPass = '';
  entrypoint = '';
  cmd = '';
  limitMem = '';
  limitCpus = '';
  netMode = 'host';

  private timer: ReturnType<typeof setInterval> | null = null;
  private readonly KEYS = ['container.instances', 'container.pull.progress', 'container.pull.detail',
                           'container.log', 'container.log.name'];

  // Logs modal (populated on demand by the `logs` command → container.log).
  logsOpen = false;
  logsName = '';
  logsText = '';

  get isAdmin(): boolean { return this.session.isAdmin; }

  get pulling(): boolean { return this.pullProgress > 0 && this.pullProgress < 100; }

  badge(state: string): string {
    switch (state) {
      case 'running':  return 'connected';
      case 'error':    return 'exited';
      case 'stopped':
      case 'idle':     return 'idle';
      default:         return 'starting';   // pulling/pulled/mounting/created/stopping
    }
  }

  // A pulled container (imageId set) can run when it isn't already in flight.
  canRun(r: ContainerRow): boolean {
    return !!r.imageId && ['pulled', 'stopped', 'error', 'idle'].includes(r.state);
  }
  canStop(r: ContainerRow): boolean {
    return ['running', 'mounting', 'created'].includes(r.state);
  }
  busy(r: ContainerRow): boolean {
    return ['pulling', 'mounting', 'created'].includes(r.state);
  }

  constructor(private http: HttpsvcService, private session: SessionService,
              private toast: ToastService, private i18n: I18nService) {}

  ngOnInit(): void {
    if (!this.isAdmin) return;
    this.poll();
    this.timer = setInterval(() => this.poll(), 2000);
  }

  ngOnDestroy(): void {
    if (this.timer) { clearInterval(this.timer); this.timer = null; }
  }

  private poll(): void {
    this.http.dbGet(this.KEYS).subscribe(r => {
      if (!r.ok || !r.data) return;
      const d = r.data;
      try {
        // Only refresh rows when this poll actually carried the key. A proxied
        // response that omits container.instances must NOT be read as "no
        // containers" — that blanks the table until the next good poll (the
        // "table flashes empty on click" symptom). Keep the previous rows.
        const raw = d['container.instances'];
        if (raw === undefined || raw === null) return;
        const arr = JSON.parse(String(raw));
        if (Array.isArray(arr)) {
          this.rows = arr.map((x: Record<string, unknown>) => ({
            name: String(x['name'] ?? ''),
            image: String(x['image'] ?? ''),
            imageId: String(x['imageId'] ?? ''),
            size: String(x['size'] ?? ''),
            state: String(x['state'] ?? 'idle'),
            ip: String(x['ip'] ?? ''),
            gateway: String(x['gateway'] ?? ''),
            net: String(x['net'] ?? 'host'),
            mem: String(x['mem'] ?? ''),
            cpus: String(x['cpus'] ?? ''),
            memUsage: String(x['memUsage'] ?? ''),
            cpuPct: String(x['cpuPct'] ?? ''),
            pid: Number(x['pid']) || 0,
            exitCode: x['exitCode'] === null || x['exitCode'] === undefined ? null : Number(x['exitCode']),
            started: Number(x['started']) || 0,
            error: String(x['error'] ?? ''),
          }));
        }
      } catch { /* keep the previous rows on a transient parse error */ }
      this.pullProgress = Math.max(0, Math.min(100, Number(d['container.pull.progress']) || 0));
      this.pullDetail   = String(d['container.pull.detail'] ?? '');
      // Refresh the open Logs modal when a `logs` command's output lands for it.
      if (this.logsOpen && String(d['container.log.name'] ?? '') === this.logsName) {
        const t = d['container.log'];
        if (t !== undefined && t !== null) this.logsText = String(t);
      }
    });
  }

  logs(r: ContainerRow): void {
    this.logsName = r.name;
    this.logsText = this.i18n.text('common.loading');
    this.logsOpen = true;
    this.sendCmd(r.name, 'logs', this.i18n.text('ct.fetching', { name: r.name }));
  }

  refreshLogs(): void {
    if (this.logsName) this.sendCmd(this.logsName, 'logs', this.i18n.text('ct.refreshing'));
  }

  // ── commands (the container.cmd.* envelope) ──────────────────────────────

  pull(): void {
    const name = this.newName.trim();
    if (!name) { this.toast.error(this.i18n.text('ct.nameRequired')); return; }
    if (!this.imageRef.trim()) { this.toast.error(this.i18n.text('ct.refRequired')); return; }
    const pairs: { key: string; value: unknown }[] = [
      { key: 'container.cmd.name',       value: name },
      { key: 'container.cmd.action',     value: 'pull' },
      { key: 'container.cmd.image',      value: this.imageRef.trim() },
      { key: 'container.cmd.net',        value: this.netMode },
      { key: 'container.cmd.mem',        value: this.limitMem },
      { key: 'container.cmd.cpus',       value: this.limitCpus },
      { key: 'container.cmd.entrypoint', value: this.entrypoint },
      { key: 'container.cmd.cmd',        value: this.cmd },
      { key: 'container.registry.user',  value: this.regUser },
    ];
    if (this.regPass) pairs.push({ key: 'container.registry.pass', value: this.regPass });
    pairs.push({ key: 'container.cmd.request', value: String(Date.now()) });
    this.http.dbSet(pairs).subscribe({
      next: (r) => {
        if (r.ok) { this.toast.success(this.i18n.text('ct.pullingAs', { image: this.imageRef, name: name })); this.regPass = ''; }
        else this.toast.error(r.err || this.i18n.text('ct.pullFailed'));
      },
      error: () => this.toast.error(this.i18n.text('ct.pullFailed')),
    });
  }

  run(r: ContainerRow): void   { this.sendCmd(r.name, 'run',    this.i18n.text('ct.starting', { name: r.name })); }
  stop(r: ContainerRow): void  { this.sendCmd(r.name, 'stop',   this.i18n.text('ct.stopping', { name: r.name })); }
  remove(r: ContainerRow): void {
    this.sendCmd(r.name, 'remove',
      this.canStop(r) ? this.i18n.text('ct.stopFirst', { name: r.name }) : this.i18n.text('ct.removing', { name: r.name }));
  }

  private sendCmd(name: string, action: string, okMsg: string): void {
    this.http.dbSet([
      { key: 'container.cmd.name',    value: name },
      { key: 'container.cmd.action',  value: action },
      { key: 'container.cmd.request', value: String(Date.now()) },
    ]).subscribe({
      next: (r) => { if (r.ok) this.toast.success(okMsg); else this.toast.error(r.err || this.i18n.text('ct.actionFailed', { action: action })); },
      error: () => this.toast.error(this.i18n.text('ct.actionFailed', { action: action })),
    });
  }
}
