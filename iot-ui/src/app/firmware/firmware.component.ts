import { HttpClient, HttpErrorResponse } from '@angular/common/http';
import { Component, OnDestroy, OnInit } from '@angular/core';
import { SessionService } from '../../common/session.service';
import { apiBase } from '../../common/httpsvc.service';
import { DataStoreService } from '../../common/datastore.service';
import { Subscription } from 'rxjs';

/// Firmware upload (ESP32-S3 only, esp32/docs/06-ota.md): sends an update
/// package to the device in pieces, then restarts it into the new slot.
/// Clarity clr-datagrid (Project Rule 4).
/// How far an update is, as the core reports it.
interface Progress {
  source: string;
  stage: string;
  size: number;
  received: number;
  written: number;
  error: string;
}

import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-firmware',
  template: `
    <div class="page">
      <h3>{{ 'cell.fw' | t }}</h3>

      <p class="note warn" *ngIf="unreachable">
        {{ 'common.noDevice' | t }}
        <button type="button" class="btn btn-sm" (click)="refresh()">{{ 'common.retry' | t }}</button>
      </p>
      <clr-datagrid [clrDgLoading]="loading">
        <clr-dg-column>{{ 'common.property' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'common.value' | t }}</clr-dg-column>
        <clr-dg-row *clrDgItems="let r of rows">
          <clr-dg-cell>{{ r.name }}</clr-dg-cell>
          <clr-dg-cell>{{ r.value }}</clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>{{ 'common.properties' | t: { n: rows.length } }}</clr-dg-footer>
      </clr-datagrid>

      <h4>{{ 'fw2.update' | t }}</h4>
      <p class="note" [innerHTML]="'fw2.choose' | t"></p>
      <p class="note warn" *ngIf="!secure">{{ 'fw2.needHttps' | t }}</p>
      <p class="note warn" *ngIf="!isAdmin">{{ 'fw2.adminOnly' | t }}</p>
      <input type="file" accept=".tar" [disabled]="busy || !isAdmin || !secure" (change)="pick($event)" />
      <div>
        <button type="button" class="btn btn-primary" [disabled]="busy || !file || !isAdmin || !secure" (click)="upload()">{{ 'fw2.install' | t }}</button>
      </div>
      <div class="bars" *ngIf="progress && progress.stage !== 'idle'">
        <div>{{ 'fw2.updateBy' | t: { source: progress.source, stage: progress.stage } }}</div>
        <div>
          <progress [max]="total" [value]="progress.received"></progress>
          {{ 'fw2.received' | t: { done: kb(progress.received), total: kb(total) } }}
        </div>
        <div>
          <progress [max]="total" [value]="progress.written"></progress>
          {{ 'fw2.written' | t: { n: kb(progress.written) } }}
        </div>
        <div class="warn" *ngIf="progress.error">{{ progress.error }}</div>
      </div>
      <p class="note" *ngIf="message" [class.warn]="failed">{{ message }}</p>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 20px 0; }
    h4 { margin-top: 24px; }
    .note { margin: 0 0 12px 0; color: #666; }
    .warn { color: #c62828; }
    progress { width: 320px; }
  `]
})
export class FirmwareComponent implements OnInit, OnDestroy {
  /// What the server takes in one request.
  private static readonly PIECE = 32 * 1024;
  private readonly url = `${apiBase()}/api/v1/update`;
  readonly secure = window.location.protocol === 'https:';
  rows: { name: string; value: string }[] = [];
  file?: File;
  busy = false;
  failed = false;
  progress?: Progress;
  message = '';
  private alive = true;
  private timer?: ReturnType<typeof setTimeout>;
  private sub?: Subscription;
  loading = false;
  unreachable = false;

  constructor(private http: HttpClient, private session: SessionService,
              private ds: DataStoreService, private i18n: I18nService) {}

  get isAdmin(): boolean { return this.session.isAdmin; }

  /// What the bars are measured against.
  get total(): number {
    return this.progress?.size || this.progress?.received || 1;
  }

  kb(bytes: number): number { return Math.round(bytes / 1024); }

  ngOnInit(): void {
    this.sub = this.ds.firmware.changes.subscribe((s) => {
      this.loading = s.loading && !s.data;
      this.unreachable = s.failed;
      if (s.data && !this.busy) this.show(s.data);
      // The next poll is timed from the answer, so requests never pile up.
      if (this.timer) clearTimeout(this.timer);
      if (!s.loading) this.schedule();
    });
    this.refresh();
  }

  ngOnDestroy(): void {
    this.alive = false;
    if (this.timer) clearTimeout(this.timer);
    this.sub?.unsubscribe();
  }

  /// Quickly while an update is under way; otherwise only often enough to
  /// notice one that the cloud started.
  private schedule(): void {
    const stage = this.progress?.stage || 'idle';
    const running = !['idle', 'installed', 'failed', 'stalled'].includes(stage);
    this.timer = setTimeout(() => {
      if (this.busy) this.schedule(); else this.refresh();
    }, running ? 2000 : 30000);
  }

  pick(event: Event): void {
    this.file = (event.target as HTMLInputElement).files?.[0] || undefined;
    this.message = '';
  }

  refresh(): void { this.ds.firmware.refresh(); }

  private show(r: any): void {
    this.progress = r.progress;
    this.rows = [
      { name: this.i18n.text('fw2.version'), value: r.version },
      { name: this.i18n.text('fw2.board'), value: r.board },
      { name: this.i18n.text('fw2.runningSlot'), value: r.running },
      { name: this.i18n.text('fw2.otherSlot'), value: r.other_version || this.i18n.text('fw2.empty') },
      { name: this.i18n.text('vpn.state'), value: r.pending ? this.i18n.text('fw2.pending') : this.i18n.text('fw2.confirmed') },
      { name: this.i18n.text('ddns.lastUpdate'), value: this.lastUpdate(r) },
    ];
  }

  /// When the last update was installed, and whether it was undone.
  private lastUpdate(r: any): string {
    const when = r.updated_at ? new Date(r.updated_at * 1000).toLocaleString(this.i18n.language.locale) : '';
    if (r.rolled_back) return when ? this.i18n.text('fw2.rolledBackAt', { when }) : this.i18n.text('fw2.rolledBack');
    return when || '—';
  }

  async upload(): Promise<void> {
    const file = this.file;
    if (!file) return;
    this.busy = true;
    this.failed = false;
    this.progress = { source: 'upload', stage: 'receiving', size: file.size, received: 0, written: 0, error: '' };
    this.message = this.i18n.text('fw2.uploading');
    let offset = 0;
    // Tells the device this upload's pieces from anyone else's.
    const id = Math.random().toString(36).slice(2);
    let retries = 0;
    while (offset < file.size) {
      const end = Math.min(offset + FirmwareComponent.PIECE, file.size);
      const piece = await file.slice(offset, end).arrayBuffer();
      try {
        const reply = await this.http.post<any>(this.url, piece, {
          params: { offset: String(offset), last: end === file.size ? '1' : '0', size: String(file.size), id },
          withCredentials: true,
        }).toPromise();
        offset = end;
        retries = 0;
        this.progress = { ...this.progress!, received: reply.received, written: reply.written,
                          stage: end === file.size ? 'installed' : 'receiving' };
      } catch (e) {
        const error = e as HttpErrorResponse;
        // A reply that was lost: the device says how far it got.
        const expected = error.status === 409 ? Number(error.error?.expected || 0) : 0;
        if (expected > 0) { offset = expected; continue; }
        if ((error.status === 0 || error.status === 503) && ++retries <= 5) { await this.wait(2000); continue; }
        this.stop(error.error?.err || this.i18n.text('common.noDevice'));
        return;
      }
    }
    await this.restart();
  }

  private stop(why: string): void {
    this.busy = false;
    this.failed = true;
    this.message = why;
    this.refresh();
  }

  /// Restarts, waits for the page to be served again (which confirms the new
  /// firmware) and reloads it.
  private async restart(): Promise<void> {
    this.message = this.i18n.text('fw2.installed');
    try {
      await this.http.post(`${apiBase()}/api/v1/system/reboot`, {},
                           { withCredentials: true }).toPromise();
    } catch { /* It may be gone before it answers. */ }
    await this.wait(8000);
    for (let i = 0; i < 60 && this.alive; i++) {
      try {
        const page = await fetch('/', { cache: 'no-store' });
        if (page.ok) { window.location.reload(); return; }
      } catch { /* Not back yet. */ }
      await this.wait(3000);
    }
    this.stop(this.i18n.text('fw2.notBack'));
  }

  private wait(ms: number): Promise<void> {
    return new Promise(resolve => setTimeout(resolve, ms));
  }
}
