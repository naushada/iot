import { Component, OnInit } from '@angular/core';
import { HttpsvcService, VpnDevice } from '../../common/httpsvc.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';

/// Per-device feature switches. Today: the VPN switch (esp32/docs/08). A device
/// with VPN off gets no certificates or VPN endpoint from the DM server, and its
/// Launch UI button is greyed out. New devices start OFF. Switching a device off
/// stops further pushes; it does not cut a tunnel that is already up.
///
/// Goes through /api/v1/cloud/vpn, which is scoped to the caller's tenant: the
/// list shows only their own devices, and a tenant operator cannot change
/// another tenant's.
@Component({
  selector: 'app-features',
  template: `
    <div class="page">
      <div class="header-row">
        <h3>Features</h3>
        <button class="btn btn-sm btn-outline" (click)="reload()" [disabled]="loading">Refresh</button>
      </div>

      <p class="hint">
        VPN is off for a new device. Switch it on to let the device receive its
        certificates and open a tunnel. Switching it off stops further pushes; a
        tunnel that is already up stays up until the device is deprovisioned.
      </p>

      <clr-datagrid>
        <clr-dg-column>Endpoint</clr-dg-column>
        <clr-dg-column *ngIf="isOperator">Tenant</clr-dg-column>
        <clr-dg-column>VPN</clr-dg-column>

        <clr-dg-row *clrDgItems="let d of devices">
          <clr-dg-cell><code>{{ d.endpoint }}</code></clr-dg-cell>
          <clr-dg-cell *ngIf="isOperator">{{ d.tenant }}</clr-dg-cell>
          <clr-dg-cell>
            <input type="checkbox" [checked]="d.enabled"
                   [disabled]="!isAdmin || d.busy"
                   [attr.aria-label]="'VPN for ' + d.endpoint"
                   (change)="toggle(d)" />
            <span class="state">{{ d.enabled ? 'on' : 'off' }}</span>
          </clr-dg-cell>
        </clr-dg-row>

        <clr-dg-footer>{{ devices.length }} device{{ devices.length === 1 ? '' : 's' }}</clr-dg-footer>
      </clr-datagrid>

      <p *ngIf="!loading && devices.length === 0" class="hint" style="margin-top:16px;">
        No devices provisioned yet.
      </p>
      <p *ngIf="!isAdmin" class="hint">You need Admin access to change these switches.</p>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    .header-row { display: flex; align-items: center; justify-content: space-between; margin: 0 0 16px 0; }
    h3 { color: #333; margin: 0; font-size: 16px; font-weight: 600; }
    .hint { color: #888; font-size: 12px; margin: 0 0 16px 0; }
    .state { margin-left: 8px; color: #666; font-size: 12px; }
  `]
})
export class FeaturesComponent implements OnInit {
  devices: Array<VpnDevice & { busy?: boolean }> = [];
  loading = false;

  get isAdmin(): boolean { return this.session.isAdmin; }
  get isOperator(): boolean { return this.session.isPlatformOperator; }

  constructor(private http: HttpsvcService, private session: SessionService,
              private toast: ToastService) {}

  ngOnInit(): void { this.reload(); }

  reload(): void {
    this.loading = true;
    this.http.getVpnDevices().subscribe({
      next: (rows) => { this.loading = false; this.devices = rows; },
      error: () => { this.loading = false; this.toast.error('Could not load devices'); }
    });
  }

  toggle(d: VpnDevice & { busy?: boolean }): void {
    const want = !d.enabled;
    d.busy = true;
    this.http.setVpnDevice(d.endpoint, want).subscribe({
      next: (r) => {
        d.busy = false;
        if (r.ok) {
          d.enabled = want;
          this.toast.success('VPN ' + (want ? 'on' : 'off') + ' for ' + d.endpoint);
        } else {
          this.toast.error(r.err || 'Change refused');
          this.reload();
        }
      },
      error: (e) => {
        d.busy = false;
        this.toast.error(e?.error?.err || 'Change failed');
        this.reload();
      }
    });
  }
}
