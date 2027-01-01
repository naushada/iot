import { Component, OnInit, OnDestroy, Input } from '@angular/core';
import { Subscription } from 'rxjs';
import { SessionService } from '../../../common/session.service';
import { PubSubService } from '../../../common/pubsubsvc.service';
import { ToastService } from '../../../common/toast.service';
import { DataStoreService } from '../../../common/datastore.service';

import { I18nService } from '../../../common/i18n/i18n.service';

@Component({
  selector: 'app-port-forward',
  template: `
    <div class="page">
      <!-- DNAT Target view -->
      <ng-container *ngIf="view === 'dnat'">
        <h3>{{ 'tab.dnat' | t }}</h3>
        <div class="form-grid" style="align-items:end;">
          <clr-input-container>
            <label>{{ 'pf.targetIp' | t }} <span class="hint">{{ 'pf.client' | t }}</span></label>
            <input clrInput [disabled]="!isAdmin" [(ngModel)]="targetIp" placeholder="192.168.1.100" />
            <clr-control-helper *dsDebug><app-ds-hint key="net.lwm2m.target.ip"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'pf.targetPort' | t }}</label>
            <input clrInput type="number" [disabled]="!isAdmin" [(ngModel)]="targetPort" />
            <clr-control-helper *dsDebug><app-ds-hint key="net.lwm2m.target.port"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <div class="btn-cell" *ngIf="isAdmin">
            <button class="btn btn-primary" (click)="saveDnat()" [disabled]="savingDnat">
              {{ (savingDnat ? 'common.saving' : 'pf.saveDnat') | t }}
            </button>
          </div>
        </div>
      </ng-container>

      <!-- Port Forward view -->
      <ng-container *ngIf="view === 'ports'">
        <h3>{{ 'pf.ports' | t }}</h3>
        <div class="form-grid" style="align-items:end;">
          <clr-input-container style="grid-column: span 2;">
            <label>{{ 'pf.portList' | t }}</label>
            <input clrInput [disabled]="!isAdmin" [(ngModel)]="forwardPorts" placeholder="80,443,5684" />
            <clr-control-helper>{{ 'pf.portsHelp' | t: { ip: targetIp || ('pf.targetIpShort' | t), port: targetPort } }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="net.forward.ports"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <div class="btn-cell" *ngIf="isAdmin">
            <button class="btn btn-primary" (click)="savePorts()" [disabled]="savingPorts">
              {{ (savingPorts ? 'common.saving' : 'pf.savePorts') | t }}
            </button>
          </div>
        </div>
      </ng-container>

      <clr-datagrid style="margin-top:24px;">
        <clr-dg-column>{{ 'common.property' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'common.value' | t }}</clr-dg-column>
        <clr-dg-row>
          <clr-dg-cell>{{ 'vpn.state' | t }}</clr-dg-cell>
          <clr-dg-cell><app-status-badge [label]="routeState || ('common.unknown' | t)" [state]="routeState||''"></app-status-badge></clr-dg-cell>
        </clr-dg-row>
        <clr-dg-row>
          <clr-dg-cell>{{ 'pf.rulesApplied' | t }}</clr-dg-cell>
          <clr-dg-cell>{{ rulesApplied }}</clr-dg-cell>
        </clr-dg-row>
        <clr-dg-row>
          <clr-dg-cell>{{ 'pf.lastApply' | t }}</clr-dg-cell>
          <clr-dg-cell>{{ lastApply || '—' }}</clr-dg-cell>
        </clr-dg-row>
      </clr-datagrid>
    </div>
  `,
  styles: [`
    .page { padding: 24px; } h3 { color: #333; margin: 0 0 20px 0; font-size: 16px; font-weight: 600; }
    .hint { color: #888; font-weight: normal; font-size: 11px; }
    .btn-cell { display: flex; align-items: flex-end; }
    .btn-cell .btn-primary { white-space: nowrap; }
  `]
})
export class PortForwardComponent implements OnInit, OnDestroy {
  // Driven by the left-nav sub-item (Port Forward vs DNAT Target). Both
  // tabs render this same component; the binding flips which view shows.
  // Without the @Input the DNAT Target tab silently showed the Port Forward
  // view, leaving net.lwm2m.target.ip unreachable from the UI.
  @Input() view: 'ports' | 'dnat' = 'ports';
  targetIp = ''; targetPort = 5684; forwardPorts = '80,443,5684';
  savingDnat = false; savingPorts = false;
  routeState = ''; rulesApplied = 0; lastApply = '';
  private sub = new Subscription();

  get isAdmin(): boolean { return this.session.isAdmin; }

  constructor(private session: SessionService,
              private toast: ToastService, private pubsub: PubSubService,
              private ds: DataStoreService, private i18n: I18nService) {}

  ngOnInit(): void {
    // Paint instantly from the shared prefetched cache, then stay live off the
    // appglobal store. The DNAT/ports keys are edited only here and aren't
    // republished by /status (they fire once when the prefetch lands); the
    // state/rules/last-apply rows are live telemetry off the shared long-poll.
    this.applyData(this.ds.snapshot());
    for (const k of ['net.lwm2m.target.ip', 'net.lwm2m.target.port', 'net.forward.ports'])
      this.sub.add(this.ds.observe(k).subscribe(() => this.applyEditable(this.ds.snapshot())));
    for (const k of ['net.state', 'net.rules.applied.count', 'net.last.apply.unix'])
      this.sub.add(this.ds.observe(k).subscribe(() => this.applyLive(this.ds.snapshot())));
  }

  private applyData(d: Record<string, unknown>): void {
    this.applyEditable(d);
    this.applyLive(d);
  }

  private applyEditable(d: Record<string, unknown>): void {
    if (d['net.lwm2m.target.ip'] != null)      this.targetIp     = String(d['net.lwm2m.target.ip']);
    if (d['net.lwm2m.target.port'] != null)    this.targetPort   = Number(d['net.lwm2m.target.port']) || 5684;
    if (d['net.forward.ports'] != null)        this.forwardPorts = String(d['net.forward.ports']);
  }

  private applyLive(d: Record<string, unknown>): void {
    if (d['net.state'] != null)                this.routeState   = String(d['net.state']);
    if (d['net.rules.applied.count'] != null)  this.rulesApplied = Number(d['net.rules.applied.count']) || 0;
    if (d['net.last.apply.unix'] != null) {
      const lu = Number(d['net.last.apply.unix']);
      this.lastApply = lu ? new Date(lu * 1000).toLocaleString() : '';
    }
  }

  saveDnat(): void {
    this.savingDnat = true;
    this.ds.write([
      { key: 'net.lwm2m.target.ip',   value: this.targetIp },
      { key: 'net.lwm2m.target.port', value: this.targetPort },
    ]).subscribe({
      next: (r) => { this.savingDnat = false; if(r.ok) this.toast.success(this.i18n.text('pf.dnatSaved')); else this.toast.error(r.err||this.i18n.text('pf.dnatFailed')); },
      error: () => { this.savingDnat = false; this.toast.error(this.i18n.text('pf.dnatFailed')); }
    });
  }

  savePorts(): void {
    this.savingPorts = true;
    this.ds.write([
      { key: 'net.forward.ports', value: this.forwardPorts },
    ]).subscribe({
      next: (r) => { this.savingPorts = false; if(r.ok) this.toast.success(this.i18n.text('pf.portsSaved')); else this.toast.error(r.err||this.i18n.text('pf.portsFailed')); },
      error: () => { this.savingPorts = false; this.toast.error(this.i18n.text('pf.portsFailed')); }
    });
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }
}
