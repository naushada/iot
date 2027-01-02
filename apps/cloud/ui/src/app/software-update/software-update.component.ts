import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { HttpsvcService } from '../../common/httpsvc.service';
import { DataStoreService } from '../../common/datastore.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';

interface FwPkg { pkg: string; version: string; arch: string; ipk_url: string; sha256: string; }
interface Ep { endpoint: string; tun_ip: string; proxy_port: number; registered: boolean; installed_version?: string; }
interface UpdStatus { serial: string; state: number; result: number; version: string; pkg?: string; ts: number; reason?: string; received?: number; total?: number; delivered?: boolean; }

@Component({
  selector: 'app-software-update',
  template: `
    <div class="page">
      <h3>Software Update</h3>

      <ng-container *ngIf="isAdmin; else noAccess">
        <!-- Select package + push to selected devices -->
        <div class="form-grid" style="align-items:end;">
          <clr-select-container>
            <label>Package</label>
            <select clrSelect [(ngModel)]="selectedUrl">
              <option value="">— select firmware —</option>
              <option *ngFor="let p of manifest" [value]="p.ipk_url">{{ p.pkg }} {{ p.version }} ({{ p.arch }})</option>
            </select>
            <clr-control-helper *dsDebug><app-ds-hint key="cloud.firmware.manifest → cloud.update.request"></app-ds-hint></clr-control-helper>
          </clr-select-container>
          <div class="btn-cell">
            <button class="btn btn-primary" (click)="pushUpdate()"
                    [disabled]="pushing || !selectedUrl || !selected.length">
              {{ pushing ? 'Pushing…' : 'Update ' + selected.length + ' device(s)' }}
            </button>
          </div>
          <div></div>
          <div></div>
        </div>
        <p class="hint" *ngIf="!manifest.length">No firmware in the catalogue yet — add one below (or seed <code>cloud.firmware.manifest</code> manually).</p>

        <!-- Add firmware: browse / drag & drop a bundle straight into the feed -->
        <h4>Add Firmware</h4>
        <div class="dropzone" [class.over]="dragOver" [class.busy]="uploading"
             (dragover)="onDragOver($event)" (dragleave)="onDragLeave($event)"
             (drop)="onDrop($event)" (click)="fileInput.click()">
          <input #fileInput type="file" accept=".ipk,.tar,.tar.gz,.tgz" hidden (change)="onPick($event)" />
          <clr-icon shape="upload-cloud" size="28"></clr-icon>
          <span *ngIf="!uploading && !pendingFile">Drag &amp; drop an <code>.ipk</code> or <code>.tar</code>/<code>.tar.gz</code> bundle, or click to browse</span>
          <span *ngIf="!uploading && pendingFile">{{ pendingFile?.name }} ({{ ((pendingFile?.size ?? 0)/1048576) | number:'1.0-1' }} MB) — confirm details and upload</span>
          <span *ngIf="uploading">Uploading {{ uploadName }} — {{ uploadPct }}%…</span>
        </div>
        <div class="form-grid" *ngIf="pendingFile" style="margin-top:12px; align-items:end;">
          <clr-input-container>
            <label>Package</label>
            <input clrInput [(ngModel)]="upPkg" placeholder="iot-bundle" />
          </clr-input-container>
          <clr-input-container>
            <label>Version</label>
            <input clrInput [(ngModel)]="upVersion" placeholder="1.1.0" />
          </clr-input-container>
          <clr-input-container>
            <label>Arch</label>
            <input clrInput [(ngModel)]="upArch" placeholder="raspberrypi3-64" />
          </clr-input-container>
          <div class="btn-cell">
            <button class="btn btn-primary" (click)="startUpload()" [disabled]="uploading || !upPkg">
              {{ uploading ? 'Uploading…' : 'Upload to feed' }}
            </button>
          </div>
        </div>

        <!-- Fetch from URL: download to the cloud feed first, then push below -->
        <h4>Fetch From URL</h4>
        <p class="hint">Give a link to an <code>.ipk</code> or <code>.tar.gz</code> bundle; the cloud
          downloads &amp; sha256-verifies it into the feed, then push it to devices below.</p>
        <div class="form-grid" style="align-items:end;">
          <clr-input-container>
            <label>Source URL</label>
            <input clrInput [(ngModel)]="fetchUrl" (blur)="onFetchUrlChange()"
                   placeholder="https://host/iot-bundle-1.3.5-raspberrypi3-64.tar.gz" />
          </clr-input-container>
          <clr-input-container>
            <label>Feed filename</label>
            <input clrInput [(ngModel)]="fetchName" placeholder="iot-bundle-1.3.5-raspberrypi3-64.tar.gz" />
          </clr-input-container>
          <clr-input-container>
            <label>Package</label>
            <input clrInput [(ngModel)]="fPkg" placeholder="iot-bundle" />
          </clr-input-container>
          <clr-input-container>
            <label>Version</label>
            <input clrInput [(ngModel)]="fVersion" placeholder="1.3.5" />
          </clr-input-container>
          <clr-input-container>
            <label>Arch</label>
            <input clrInput [(ngModel)]="fArch" placeholder="raspberrypi3-64" />
          </clr-input-container>
          <clr-input-container>
            <label>Expected sha256 (optional)</label>
            <input clrInput [(ngModel)]="fSha" placeholder="pin to verify — blank accepts as-is" />
          </clr-input-container>
          <div class="btn-cell">
            <button class="btn btn-primary" (click)="fetchFromUrl()"
                    [disabled]="fetching || !fetchUrl || !fetchName">
              {{ fetching ? 'Fetching…' : 'Fetch to feed' }}
            </button>
          </div>
          <div></div>
        </div>
        <p class="hint" *ngIf="fetchStatus" [class.err-hint]="fetchStatus.state==='error'">
          {{ fetchStatus.name }} — {{ fetchStatus.state }}<span *ngIf="fetchStatus.err">: {{ fetchStatus.err }}</span>
          <span *ngIf="fetchStatus.sha256"> (sha256 {{ fetchStatus.sha256 | slice:0:12 }}…)</span>
        </p>

        <!-- Target devices (multi-select) -->
        <h4>Target Devices</h4>
        <clr-datagrid [(clrDgSelected)]="selected">
          <clr-dg-column>Endpoint</clr-dg-column>
          <clr-dg-column>State</clr-dg-column>
          <clr-dg-column>Tunnel IP</clr-dg-column>
          <clr-dg-column>Installed</clr-dg-column>

          <clr-dg-row *clrDgItems="let e of endpoints" [clrDgItem]="e">
            <clr-dg-cell><code>{{ e.endpoint }}</code></clr-dg-cell>
            <clr-dg-cell>
              <app-status-badge [label]="e.registered ? 'online' : 'offline'"
                [state]="e.registered ? 'connected' : 'exited'"></app-status-badge>
            </clr-dg-cell>
            <clr-dg-cell><code>{{ e.tun_ip }}</code></clr-dg-cell>
            <clr-dg-cell>{{ e.installed_version || '—' }}</clr-dg-cell>
          </clr-dg-row>

          <clr-dg-footer>{{ endpoints.length }} device{{ endpoints.length===1?'':'s' }}</clr-dg-footer>
        </clr-datagrid>

        <!-- Update status -->
        <h4 style="margin-top:28px;">Update Status</h4>
        <clr-datagrid>
          <clr-dg-column>Endpoint</clr-dg-column>
          <clr-dg-column>Package</clr-dg-column>
          <clr-dg-column>State</clr-dg-column>
          <clr-dg-column>Progress</clr-dg-column>
          <clr-dg-column>Result</clr-dg-column>
          <clr-dg-column>Version</clr-dg-column>
          <clr-dg-column>Actions</clr-dg-column>

          <clr-dg-row *clrDgItems="let s of status">
            <clr-dg-cell><code>{{ s.serial }}</code></clr-dg-cell>
            <clr-dg-cell>{{ s.pkg || '—' }}</clr-dg-cell>
            <clr-dg-cell>
              <clr-icon *ngIf="waiting(s)" [attr.shape]="waiting(s) === 'queued' ? 'clock' : 'disconnect'"
                size="16"></clr-icon>
              <app-status-badge [label]="waiting(s) || phaseLabel(s)"
                [state]="waiting(s) ? 'idle' : phaseState(s)"></app-status-badge>
            </clr-dg-cell>
            <clr-dg-cell>
              <span class="pbar-pct" *ngIf="waiting(s)">—</span>
              <ng-container *ngIf="!waiting(s)">
              <div class="pbar"><span [style.width.%]="s.result>=5 ? 100 : progressPct(s)"
                [class.err]="s.result>=5" [class.busy]="s.result<5 && progressPct(s)===null"></span></div>
              <span class="pbar-pct" *ngIf="s.result<5">{{ progressPct(s)===null ? 'computing…' : progressPct(s) + '%' }}</span>
              <div class="hint" *ngIf="s.state===1 && s.total && !finishing(s)">{{ kb(s.received) }} of {{ kb(s.total) }} KB</div>
              <div class="hint" *ngIf="finishing(s)==='flashing'">Flashing…</div>
              <div class="hint" *ngIf="finishing(s)==='restarting'">Downloaded and checked. Restarting…</div>
              </ng-container>
            </clr-dg-cell>
            <clr-dg-cell>
              <app-status-badge [label]="resultLabel(s.result)"
                [state]="s.result===1 ? 'connected' : (s.result>=5 ? 'exited' : 'idle')"></app-status-badge>
              <!-- Device-reported cause (iot.update.reason via /5/0/26), so a
                   failed campaign says WHY ("no .ipk in bundle"), not just 9. -->
              <div class="reason" *ngIf="s.reason"
                   [class.err-hint]="s.result>=5 && s.result<10">{{ s.reason }}</div>
            </clr-dg-cell>
            <clr-dg-cell>{{ s.version || '—' }}</clr-dg-cell>
            <clr-dg-cell>
              <!-- Abort a stuck/in-flight campaign (result still pending). Stops
                   the cloud re-pushing Object 5 and marks the row cancelled; an
                   install already running on the device can't be interrupted. -->
              <button class="btn btn-sm btn-danger-outline" *ngIf="s.result===0"
                      [disabled]="aborting===s.serial" (click)="abort(s)">
                {{ aborting===s.serial ? 'Aborting…' : 'Abort' }}
              </button>
            </clr-dg-cell>
          </clr-dg-row>

          <clr-dg-footer>{{ status.length }} job{{ status.length===1?'':'s' }}</clr-dg-footer>
        </clr-datagrid>
      </ng-container>

      <ng-template #noAccess><p class="hint">You need Admin access to push updates.</p></ng-template>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { color: #333; margin: 0 0 16px 0; font-size: 16px; font-weight: 600; }
    h4 { color: #555; margin: 18px 0 10px 0; font-size: 13px; font-weight: 600; }
    .hint { color: #888; font-size: 12px; margin-top: 8px; }
    .err-hint { color: #c92100; }
    .reason { color: #888; font-size: 11px; margin-top: 2px; max-width: 260px; }
    .btn-cell { display: flex; align-items: flex-end; }
    .btn-cell .btn-primary { white-space: nowrap; }
    .pbar { display: inline-block; width: 90px; height: 8px; background: #e0e6e9;
      border-radius: 4px; overflow: hidden; vertical-align: middle; }
    .pbar > span { display: block; height: 100%; background: #0072a3;
      transition: width 0.3s ease; border-radius: 4px; }
    .pbar > span.err { background: #c92100; }
    .pbar span.busy { width: 35%; animation: pbar-busy 1.4s ease-in-out infinite; }
    @keyframes pbar-busy { from { margin-left: 0; } 50% { margin-left: 65%; } to { margin-left: 0; } }
    .pbar-pct { margin-left: 6px; font-size: 12px; color: #607d8b; vertical-align: middle; }
    .dropzone { display: flex; align-items: center; gap: 12px; padding: 18px;
      border: 2px dashed #b0bec5; border-radius: 8px; color: #607d8b;
      cursor: pointer; font-size: 13px; transition: all 0.15s; background: #fafcfd; }
    .dropzone:hover, .dropzone.over { border-color: #0072a3; color: #0072a3; background: #f0f8fc; }
    .dropzone.busy { opacity: 0.6; pointer-events: none; }
  `]
})
export class SoftwareUpdateComponent implements OnInit, OnDestroy {
  manifest: FwPkg[] = [];
  endpoints: Ep[] = [];
  status: UpdStatus[] = [];
  selected: Ep[] = [];
  selectedUrl = '';
  pushing = false;
  aborting = '';            // serial of the row whose abort is in flight
  // Firmware upload (browse / drag-drop into the feed)
  dragOver = false;
  uploading = false;
  uploadName = '';
  uploadPct = 0;
  pendingFile: File | null = null;
  upPkg = '';
  upVersion = '';
  upArch = '';
  // Fetch-from-URL (download to the cloud feed, then push like an upload)
  fetchUrl = '';
  fetchName = '';
  fPkg = '';
  fVersion = '';
  fArch = '';
  fSha = '';
  fetching = false;
  fetchStatus: { state?: string; name?: string; err?: string; sha256?: string } | null = null;
  private static readonly CHUNK = 4 * 1024 * 1024;
  private active = true;
  private sub = new Subscription();

  get isAdmin(): boolean { return this.session.isAdmin; }

  constructor(private http: HttpsvcService, private ds: DataStoreService,
              private session: SessionService, private toast: ToastService) {}

  ngOnInit(): void {
    if (!this.isAdmin) return;
    this.loadManifest();
    this.pollEndpoints();
    // Per-device OTA push progress live off the single shared /status stream
    // (the long-poll wakes on cloud.update.status) — no per-page 5s self-poll.
    this.sub.add(this.ds.observe('cloud.update.status').subscribe((v) => {
      try { const a = JSON.parse(String(v ?? '[]')); this.status = Array.isArray(a) ? a : []; }
      catch { this.status = []; }
    }));
    // Fetch-from-URL progress (iot-httpd downloads in the background). The key
    // is shared + observe() replays the last (possibly stale 'done') value on
    // load, so only react while a fetch WE started is in flight.
    this.sub.add(this.ds.observe('cloud.firmware.fetch.status').subscribe((v) => {
      if (!this.fetching) return;
      try {
        const s = JSON.parse(String(v ?? '{}'));
        if (s && s.state) this.fetchStatus = s;
        if (s?.state === 'done') {
          this.fetching = false;
          this.toast.success('Added ' + (s.name || 'firmware') + ' to the feed');
          this.loadManifest();   // dropdown picks up the new row
          this.fetchUrl = this.fetchName = this.fPkg = this.fVersion = this.fArch = this.fSha = '';
        } else if (s?.state === 'error') {
          this.fetching = false;
          this.toast.error('Fetch failed: ' + (s.err || 'unknown'));
        }
      } catch { /* ignore */ }
    }));
  }

  private loadManifest(): void {
    this.http.dbGet(['cloud.firmware.manifest']).subscribe({
      next: (r) => {
        if (r.ok && r.data) {
          try { const a = JSON.parse(String((r.data as Record<string, unknown>)['cloud.firmware.manifest'] || '[]'));
                this.manifest = Array.isArray(a) ? a : []; } catch { this.manifest = []; }
        }
      }
    });
  }

  private pollEndpoints(): void {
    if (!this.active) return;
    this.http.getCloudEndpoints().subscribe({
      next: (eps) => {
        const fresh = eps as Ep[];
        // The 5s poll replaces `endpoints` with fresh objects; Clarity's
        // clrDgSelected tracks selection by object REFERENCE, so without this
        // the operator's selection is silently dropped on every refresh (and
        // appears to vanish when they click the upload area mid-poll). Re-point
        // `selected` at the new row objects that share the same endpoint id.
        if (this.selected.length) {
          const selKeys = new Set(this.selected.map(e => e.endpoint));
          this.selected = fresh.filter(e => selKeys.has(e.endpoint));
        }
        this.endpoints = fresh;
        if (this.active) setTimeout(() => this.pollEndpoints(), 5000);
      },
      error: () => { if (this.active) setTimeout(() => this.pollEndpoints(), 5000); }
    });
  }


  stateLabel(s: number): string {
    return ['idle', 'downloading', 'downloaded', 'updating'][s] || 'unknown';
  }
  // Lifecycle phase for the State column. A terminal `result` wins over the raw
  // Object-5 `state`, which can stay at 'updating'/3 after the device reports
  // success then restarts mid-report — so a finished job never shows 'updating'
  // next to a 'success' result.
  phaseLabel(s: UpdStatus): string {
    if (s.result === 1) return 'done';
    if (s.result >= 5) return 'failed';
    if (this.finishing(s)) return this.finishing(s);
    return this.stateLabel(s.state);
  }
  phaseState(s: UpdStatus): string {
    if (s.result === 1) return 'connected';
    if (s.result >= 5) return 'exited';
    return s.state >= 1 ? 'idle' : 'connected';   // in-flight
  }
  resultLabel(r: number): string {
    if (r === 0) return '—';
    if (r === 1) return 'success';
    if (r === 5) return 'integrity error';
    if (r === 8) return 'uri error';
    if (r === 9) return 'install error';
    if (r === 10) return 'skipped';
    if (r === 11) return 'cancelled';
    if (r === 12) return 'expired';
    return 'error ' + r;
  }
  kb(bytes?: number): number { return Math.round((bytes || 0) / 1024); }

  // The end of an update, or '' before it. 'flashing': all but the last bytes
  // have arrived, and the device is writing and checking them. 'restarting':
  // it has the whole package. Its last reports are often lost, so either can
  // stand until it registers with the new version.
  finishing(s: UpdStatus): '' | 'flashing' | 'restarting' {
    if (s.result !== 0 || s.state !== 1 || !s.total) return '';
    const received = s.received || 0;
    if (received >= s.total) return 'restarting';
    return received >= 0.99 * s.total ? 'flashing' : '';
  }

  // Why an unfinished job is not moving, or '' when it is: not yet at the
  // device, or at a device that has since gone quiet.
  waiting(s: UpdStatus): string {
    if (s.result !== 0 || this.finishing(s)) return '';  // it restarts here
    if (s.delivered === false) return 'queued';
    const ep = this.endpoints.find(e => e.endpoint === s.serial);
    return ep && !ep.registered ? 'waiting for device' : '';
  }

  /// Only what was measured: a device that notifies its download (ESP32,
  /// /5/0/27) gives byte counts, and success or the target version running
  /// means 100%. Anything else is null, shown as "computing…".
  progressPct(s: UpdStatus): number | null {
    if (s.result === 1) return 100;
    const ep = this.endpoints.find(e => e.endpoint === s.serial);
    if (ep?.installed_version && ep.installed_version === s.version) return 100;
    if (s.state === 1 && s.total) {
      return Math.min(99, Math.floor(100 * (s.received || 0) / s.total));
    }
    return null;
  }

  pushUpdate(): void {
    const pkg = this.manifest.find(p => p.ipk_url === this.selectedUrl);
    if (!pkg) { this.toast.error('Select a package'); return; }
    if (!this.selected.length) { this.toast.error('Select target devices'); return; }
    this.pushing = true;
    const req = {
      serials: this.selected.map(e => e.endpoint),
      pkg: pkg.pkg, version: pkg.version, url: pkg.ipk_url, sha256: pkg.sha256,
    };
    this.http.dbSet([{ key: 'cloud.update.request', value: JSON.stringify(req) }]).subscribe({
      next: (r) => {
        this.pushing = false;
        if (r.ok) {
          this.toast.success('Update queued for ' + req.serials.length + ' device(s)');
          // Optimistic: show the new in-flight jobs immediately (mirrors what
          // the cloud writes to cloud.update.status) instead of leaving the
          // previous campaign's stale rows on screen until the next long-poll
          // wake. observe('cloud.update.status') then keeps them live as the
          // device reports download/install progress.
          const ts = Date.now();
          this.status = req.serials.map(serial => ({
            serial, state: 1, result: 0, version: req.version, pkg: req.pkg, ts,
          }));
        }
        else { this.toast.error(r.err || 'Update failed'); }
      },
      error: () => { this.pushing = false; this.toast.error('Update failed'); }
    });
  }

  abort(s: UpdStatus): void {
    this.aborting = s.serial;
    this.http.dbSet([{ key: 'cloud.update.abort', value: s.serial }]).subscribe({
      next: (r) => {
        this.aborting = '';
        if (r.ok) {
          this.toast.success('Update aborted for ' + s.serial);
          // Optimistic: mark the row cancelled now (iot-cloudd drops the pending
          // job + sets result 11; observe() then confirms).
          s.state = 0; s.result = 11;
        } else { this.toast.error(r.err || 'Abort failed'); }
      },
      error: () => { this.aborting = ''; this.toast.error('Abort failed'); }
    });
  }

  // ── Firmware upload (browse / drag-drop into the cloud feed) ───────
  onDragOver(e: DragEvent): void { e.preventDefault(); this.dragOver = true; }
  onDragLeave(e: DragEvent): void { e.preventDefault(); this.dragOver = false; }
  onDrop(e: DragEvent): void {
    e.preventDefault(); this.dragOver = false;
    const f = e.dataTransfer?.files?.[0]; if (f) this.stageFile(f);
  }
  onPick(e: Event): void {
    const input = e.target as HTMLInputElement;
    const f = input.files?.[0]; if (f) this.stageFile(f);
    input.value = '';   // allow re-picking the same file
  }

  // Stage the file + pre-fill pkg/version/arch from its name (operator edits).
  private stageFile(f: File): void {
    // .tar covers a .tar.gz the operator's browser auto-decompressed on
    // download; the device detects gzip by content, so it installs the same.
    if (!/\.(ipk|tar\.gz|tgz|tar)$/i.test(f.name)) {
      this.toast.error('Pick a .ipk, .tar, .tar.gz or .tgz file'); return;
    }
    this.pendingFile = f;
    const base = f.name.replace(/\.(tar\.gz|tgz|tar|ipk)$/i, '');
    this.upPkg = base; this.upVersion = ''; this.upArch = '';
    // .ipk = name_version_arch ; bundle = pkg-version-arch (version starts w/ a digit)
    const esp = base.match(/^iot-(esp32[a-z0-9]*)-(\d.*)$/);
    let m = esp ? [esp[0], 'iot-' + esp[1], esp[2], esp[1]] as string[]
                : base.match(/^(.+)_([^_]+)_([^_]+)$/);
    if (!m) m = base.match(/^(.+)-(\d[\w.+]*)-([\w.+-]+)$/);
    if (m) { this.upPkg = m[1]; this.upVersion = m[2]; this.upArch = m[3]; }
  }

  startUpload(): void {
    const file = this.pendingFile;
    if (!file || this.uploading || !this.upPkg) return;
    this.uploading = true; this.uploadName = file.name; this.uploadPct = 0;
    const total = file.size;
    const sendFrom = (offset: number): void => {
      const end = Math.min(offset + SoftwareUpdateComponent.CHUNK, total);
      const final = end >= total;
      this.sub.add(this.http.uploadFirmwareChunk(file.name, this.upVersion, this.upArch,
          this.upPkg, file.slice(offset, end), offset, final).subscribe({
        next: (r) => {
          if (!r.ok) { this.uploading = false; this.toast.error(r.err || 'Upload failed'); return; }
          this.uploadPct = total ? Math.round((end / total) * 100) : 100;
          if (final) {
            this.uploading = false; this.pendingFile = null;
            this.toast.success('Added ' + file.name + ' to the firmware feed');
            this.loadManifest();   // dropdown picks up the new row
          } else { sendFrom(end); }
        },
        error: (e) => { this.uploading = false; this.toast.error(e?.error?.err || 'Upload failed'); }
      }));
    };
    sendFrom(0);
  }

  // ── Fetch from URL (cloud downloads into the feed, then push as usual) ──
  // Pre-fill the feed filename + pkg/version/arch from the URL's last path
  // segment (operator can edit). Mirrors stageFile()'s filename parsing.
  onFetchUrlChange(): void {
    const u = this.fetchUrl.trim();
    if (!u) return;
    const path = u.split('?')[0].split('#')[0];
    let base = path.substring(path.lastIndexOf('/') + 1);
    try { base = decodeURIComponent(base); } catch { /* keep raw */ }
    if (!base || !/\.(ipk|tar\.gz|tgz|tar|raucb)$/i.test(base)) return;
    if (!this.fetchName) this.fetchName = base;
    const stem = base.replace(/\.(tar\.gz|tgz|tar|ipk|raucb)$/i, '');
    // .ipk = name_version_arch ; bundle = pkg-version-arch (version starts w/ a digit)
    const esp = stem.match(/^iot-(esp32[a-z0-9]*)-(\d.*)$/);
    let m = esp ? [esp[0], 'iot-' + esp[1], esp[2], esp[1]] as string[]
                : stem.match(/^(.+)_([^_]+)_([^_]+)$/);
    if (!m) m = stem.match(/^(.+)-(\d[\w.+]*)-([\w.+-]+)$/);
    if (m) {
      if (!this.fPkg) this.fPkg = m[1];
      if (!this.fVersion) this.fVersion = m[2];
      if (!this.fArch) this.fArch = m[3];
    } else if (!this.fPkg) { this.fPkg = stem; }
  }

  fetchFromUrl(): void {
    if (this.fetching) return;
    if (!this.fetchUrl.trim() || !this.fetchName.trim()) {
      this.toast.error('Enter a source URL and a feed filename'); return;
    }
    this.fetching = true;
    this.fetchStatus = { state: 'downloading', name: this.fetchName.trim() };
    this.http.fetchFirmware({
      url: this.fetchUrl.trim(), name: this.fetchName.trim(),
      version: this.fVersion.trim(), arch: this.fArch.trim(),
      pkg: this.fPkg.trim(), sha256: this.fSha.trim() || undefined,
    }).subscribe({
      // 202 Accepted: the download continues server-side; progress + completion
      // arrive via observe('cloud.firmware.fetch.status') above. Only a
      // validation reject (bad url/name) lands here / in error.
      next: (r) => {
        if (!r.ok) { this.fetching = false; this.fetchStatus = null; this.toast.error(r.err || 'Fetch rejected'); return; }
        this.toast.success('Fetching ' + this.fetchName.trim() + ' to the feed…');
      },
      error: (e) => { this.fetching = false; this.fetchStatus = null; this.toast.error(e?.error?.err || 'Fetch failed'); }
    });
  }

  ngOnDestroy(): void { this.active = false; this.sub.unsubscribe(); }
}
