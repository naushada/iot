import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { HttpsvcService } from '../../../common/httpsvc.service';
import { DataStoreService } from '../../../common/datastore.service';
import { WifiStatus } from '../../../common/app-globals';

interface ScanEntry { ssid: string; bssid: string; signal: number; flags: string; }

import { I18nService } from '../../../common/i18n/i18n.service';

@Component({
  selector: 'app-wifi-scan',
  template: `
    <div class="page">
      <div style="display:flex;align-items:center;gap:12px;margin-bottom:20px;">
        <h3 style="margin:0;">{{ 'scan.title' | t }}</h3>
        <button class="btn btn-primary btn-sm" (click)="scan()" [disabled]="scanning">
          {{ (scanning ? 'scan.scanning' : 'scan.now') | t }}
        </button>
        <span *ngIf="scanMsg" [style.color]="scanOk?'#66bb6a':'#c62828'">{{ scanMsg }}</span>
        <span style="margin-inline-start:auto;font-size:12px;color:#757575;">
          {{ status?.ssid ? ('scan.connectedTo' | t: { ssid: status.ssid || '' }) : ('state.disconnected' | t) }}
          <span *ngIf="status?.rssi != null"> &middot; {{ status.rssi }} dBm</span>
        </span>
      </div>

      <clr-datagrid *ngIf="results.length > 0">
        <clr-dg-column>SSID</clr-dg-column>
        <clr-dg-column>BSSID</clr-dg-column>
        <clr-dg-column>{{ 'scan.signal' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'scan.flags' | t }}</clr-dg-column>

        <clr-dg-row *clrDgItems="let r of results">
          <clr-dg-cell><strong>{{ r.ssid || ('scan.hidden' | t) }}</strong></clr-dg-cell>
          <clr-dg-cell><code>{{ r.bssid }}</code></clr-dg-cell>
          <clr-dg-cell>
            <span class="signal-bars">
              <span class="bar" *ngFor="let b of [1,2,3,4]" [class.active]="r.signal > (-80+b*5)" [style.height.px]="4+b*3"></span>
            </span>
            {{ r.signal }} dBm
          </clr-dg-cell>
          <clr-dg-cell><span class="flags">{{ r.flags }}</span></clr-dg-cell>
        </clr-dg-row>

        <clr-dg-footer>{{ 'scan.found' | t: { n: results.length } }}</clr-dg-footer>
      </clr-datagrid>
      <p *ngIf="results.length===0 && !loading" style="color:#757575;">{{ 'scan.empty' | t }}</p>
      <p *ngIf="loading">{{ 'common.loading' | t }}</p>
    </div>
  `,
  styles: [`
    .page { padding: 24px; } h3 { font-size: 16px; font-weight: 600; color: #333; }
    .signal-bars { display: inline-flex; align-items: flex-end; gap: 1px; height: 14px; margin-inline-end: 6px; vertical-align: middle; }
    .bar { width: 3px; background: #555; border-radius: 1px; }
    .bar.active { background: #2e7d32; }
    .flags { font-size: 11px; color: #9e9e9e; }
  `]
})
export class WifiScanComponent implements OnInit, OnDestroy {
  results: ScanEntry[] = [];
  status: WifiStatus = {};
  loading = true; scanning = false; scanMsg = ''; scanOk = false;
  private sub = new Subscription();

  constructor(private http: HttpsvcService, private ds: DataStoreService, private i18n: I18nService) {}

  /// Connection status rides the single shared /status stream; scan results
  /// (wifi.scan.results — large/volatile, not cached) are fetched on each
  /// snapshot tick and on demand. No per-page long-poll.
  ngOnInit(): void {
    this.tryParseScan();   // show any existing results immediately
    this.sub.add(this.ds.observeStatus().subscribe((s) => {
      this.status = s.wifi || {};
      this.tryParseScan();
      this.loading = false;
    }));
  }

  tryParseScan(): void {
    this.http.dbGet(['wifi.scan.results']).subscribe({
      next: (r) => { if (r.ok && r.data) this.tryParse(r.data['wifi.scan.results'] as string); }
    });
  }

  tryParse(raw: string): void {
    if (!raw) return;
    try { this.results = JSON.parse(raw); } catch { this.results = []; }
  }

  scan(): void {
    this.scanning = true; this.scanMsg = '';
    this.http.triggerScan().subscribe({
      next: (r) => {
        this.scanning = false;
        this.scanOk = r.ok;
        this.scanMsg = r.ok
          ? this.i18n.text('scan.triggered', { n: r.scan_request ?? '' })
          : this.i18n.text('common.error', { err: r.err ?? '' });
        if (r.ok) setTimeout(() => this.tryParseScan(), 3000);
      },
      error: () => { this.scanning = false; this.scanOk = false; this.scanMsg = this.i18n.text('scan.failed'); }
    });
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }
}
