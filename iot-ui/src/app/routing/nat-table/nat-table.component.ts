import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { DataStoreService } from '../../../common/datastore.service';
import { NatFlow } from '../../../common/app-globals';

/// Routing → NAT: the connections of the clients behind the device's access
/// point, as the router sees them (lwIP keeps its own NAT table private, so the
/// firmware counts what it forwards). Read off the shared /status stream
/// (net.nat.flows). Clarity clr-datagrid (Project Rule 4).
@Component({
  selector: 'app-nat-table',
  template: `
    <div class="page">
      <h3>NAT <app-ds-hint *dsDebug key="net.nat.flows"></app-ds-hint></h3>
      <p class="note">
        {{ 'nat.note' | t }}
      </p>
      <clr-datagrid>
        <clr-dg-column>{{ 'vpn.protocol' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'nat.client' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'nat.destination' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'nat.packets' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'nat.bytes' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'nat.idle' | t }}</clr-dg-column>

        <clr-dg-placeholder>{{ 'nat.empty' | t }}</clr-dg-placeholder>

        <clr-dg-row *clrDgItems="let f of flows">
          <clr-dg-cell>{{ f.proto | uppercase }}</clr-dg-cell>
          <clr-dg-cell>{{ f.src }}</clr-dg-cell>
          <clr-dg-cell>{{ f.dst }}</clr-dg-cell>
          <clr-dg-cell>{{ f.packets }}</clr-dg-cell>
          <clr-dg-cell>{{ f.bytes }}</clr-dg-cell>
          <clr-dg-cell>{{ f.age }}</clr-dg-cell>
        </clr-dg-row>

        <clr-dg-footer>{{ (flows.length === 1 ? 'count.flow.one' : 'count.flow.many') | t: { n: flows.length } }}</clr-dg-footer>
      </clr-datagrid>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 12px 0; }
    .note { margin: 0 0 16px 0; color: #666; }
  `]
})
export class NatTableComponent implements OnInit, OnDestroy {
  flows: NatFlow[] = [];
  private sub = new Subscription();

  constructor(private ds: DataStoreService) {}

  ngOnInit(): void {
    this.sub.add(this.ds.observeStatus().subscribe((s) => {
      const text = s.routing?.nat_flows;
      try {
        const parsed = typeof text === 'string' ? JSON.parse(text) : text;
        this.flows = Array.isArray(parsed) ? parsed : [];
      } catch { this.flows = []; }
    }));
  }
  ngOnDestroy(): void { this.sub.unsubscribe(); }
}
