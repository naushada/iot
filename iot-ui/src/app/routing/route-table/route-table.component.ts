import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { DataStoreService } from '../../../common/datastore.service';
import { RouteEntry, IfaceEntry, RoutingStatus, WanStatus } from '../../../common/app-globals';

/// Routing → Routes: the device's live routing information — kernel routing
/// table, interface list, default gateway and resolvers. Published by
/// net-router every poll tick (net.routes / net.ifaces / net.dns) and read
/// off the shared /status stream. Clarity clr-datagrid (Project Rule 4).
@Component({
  selector: 'app-route-table',
  template: `
    <div class="page">
      <h3>{{ 'tab.routes' | t }}</h3>

      <clr-datagrid class="summary">
        <clr-dg-column>{{ 'common.property' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'common.value' | t }}</clr-dg-column>
        <clr-dg-row>
          <clr-dg-cell>{{ 'rt.routerState' | t }} <app-ds-hint *dsDebug key="net.state"></app-ds-hint></clr-dg-cell>
          <clr-dg-cell><app-status-badge [label]="r.state || ('common.unknown' | t)" [state]="r.state || ''"></app-status-badge></clr-dg-cell>
        </clr-dg-row>
        <clr-dg-row>
          <clr-dg-cell>{{ 'prio.active' | t }} <app-ds-hint *dsDebug key="net.iface.active"></app-ds-hint></clr-dg-cell>
          <clr-dg-cell>{{ wan.active_iface || '—' }}</clr-dg-cell>
        </clr-dg-row>
        <clr-dg-row>
          <clr-dg-cell>{{ 'rt.defaultGw' | t }}</clr-dg-cell>
          <clr-dg-cell>{{ defaultGateway || '—' }}</clr-dg-cell>
        </clr-dg-row>
        <clr-dg-row>
          <clr-dg-cell>DNS <app-ds-hint *dsDebug key="net.dns"></app-ds-hint></clr-dg-cell>
          <clr-dg-cell>{{ r.dns || '—' }}</clr-dg-cell>
        </clr-dg-row>
      </clr-datagrid>

      <h4>{{ 'rt.table' | t }} <app-ds-hint *dsDebug key="net.routes"></app-ds-hint></h4>
      <clr-datagrid>
        <clr-dg-column>{{ 'nat.destination' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'vpn.gateway' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'wifi.iface' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'vpn.protocol' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'rt.scope' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'rt.source' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'rt.metric' | t }}</clr-dg-column>

        <clr-dg-placeholder>{{ 'rt.noRoutes' | t }}</clr-dg-placeholder>

        <clr-dg-row *clrDgItems="let rt of routes">
          <clr-dg-cell>{{ rt.dst || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ rt.gateway || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ rt.dev || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ rt.proto || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ rt.scope || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ rt.prefsrc || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ rt.metric || '—' }}</clr-dg-cell>
        </clr-dg-row>

        <clr-dg-footer>{{ (routes.length === 1 ? 'count.route.one' : 'count.route.many') | t: { n: routes.length } }}</clr-dg-footer>
      </clr-datagrid>

      <h4>{{ 'rt.ifaces' | t }} <app-ds-hint *dsDebug key="net.ifaces"></app-ds-hint></h4>
      <clr-datagrid>
        <clr-dg-column>{{ 'rt.name' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'vpn.state' | t }}</clr-dg-column>
        <clr-dg-column>IPv4</clr-dg-column>
        <clr-dg-column>MAC</clr-dg-column>

        <clr-dg-placeholder>{{ 'rt.noIfaces' | t }}</clr-dg-placeholder>

        <clr-dg-row *clrDgItems="let i of ifaces">
          <clr-dg-cell>{{ i.name || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ i.state || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ i.ip || '—' }}</clr-dg-cell>
          <clr-dg-cell>{{ i.mac || '—' }}</clr-dg-cell>
        </clr-dg-row>

        <clr-dg-footer>{{ (ifaces.length === 1 ? 'count.iface.one' : 'count.iface.many') | t: { n: ifaces.length } }}</clr-dg-footer>
      </clr-datagrid>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 20px 0; }
    h4 { font-size: 14px; font-weight: 600; color: #333; margin: 24px 0 10px 0; }
    .summary { max-width: 560px; }
  `]
})
export class RouteTableComponent implements OnInit, OnDestroy {
  r: RoutingStatus = {};
  wan: WanStatus = {};
  private sub = new Subscription();

  get routes(): RouteEntry[] { return this.list<RouteEntry>(this.r.routes); }
  get ifaces(): IfaceEntry[] { return this.list<IfaceEntry>(this.r.ifaces); }

  /// The Linux device sends an array, the ESP32 the same array as JSON text.
  private list<T>(v: T[] | string | undefined): T[] {
    try {
      const p = typeof v === 'string' ? JSON.parse(v) : v;
      return Array.isArray(p) ? p : [];
    } catch { return []; }
  }

  get defaultGateway(): string {
    const d = this.routes.find(rt => rt.dst === 'default' && rt.gateway);
    return d?.gateway || '';
  }

  constructor(private ds: DataStoreService) {}

  ngOnInit(): void {
    this.sub.add(this.ds.observeStatus().subscribe((s) => {
      this.r = s.routing || {};
      this.wan = s.wan || {};
    }));
  }
  ngOnDestroy(): void { this.sub.unsubscribe(); }
}
