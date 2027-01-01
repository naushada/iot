import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { DataStoreService } from '../../common/datastore.service';

/// Vehicle telemetry (CAN/OBD-II ISO 15765-4) read live from vehicle.*,
/// published by the iot-vehicled daemon. These keys are volatile and not on the
/// /status stream, so they are polled: 2s after each answer, 10s with no data. Property/Value
/// datagrid (Project Rule 4).
import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-vehicle-status',
  template: `
    <div class="page">
      <h3>{{ 'vehicle.title' | t }}</h3>
      <p class="hint">
        {{ 'vehicle.busLink' | t }}
        <span [style.color]="link==='up' ? '#2e7d32' : (link==='no-ecu' ? '#b26a00' : '#c62828')">
          {{ linkLabel }}
        </span>
      </p>
      <p class="hint" *ngIf="!hasData">
        {{ 'vehicle.none' | t }}
      </p>
      <clr-datagrid>
        <clr-dg-column>{{ 'scan.signal' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'common.value' | t }}</clr-dg-column>

        <clr-dg-row *clrDgItems="let row of rows">
          <clr-dg-cell>
            {{ row.key }}
            <app-ds-hint *dsDebug [key]="row.dsKey"></app-ds-hint>
          </clr-dg-cell>
          <clr-dg-cell>{{ row.value }}</clr-dg-cell>
        </clr-dg-row>

        <clr-dg-footer>{{ 'vehicle.count' | t: { n: rows.length } }}</clr-dg-footer>
      </clr-datagrid>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 20px 0; }
    .hint { color: #888; font-size: 13px; margin: 0 0 16px 0; }
  `]
})
export class VehicleStatusComponent implements OnInit, OnDestroy {
  d: Record<string, unknown> = {};
  private sub = new Subscription();
  get link(): string { return (this.d['vehicle.link'] as string) || 'down'; }
  get linkLabel(): string {
    return this.link === 'up' ? this.i18n.text('state.connected')
         : this.link === 'no-ecu' ? this.i18n.text('vehicle.noEcu')
         : this.i18n.text('vehicle.down');
  }
  get hasData(): boolean {
    return ['vehicle.speed', 'vehicle.rpm', 'vehicle.coolant', 'vehicle.throttle',
            'vehicle.load', 'vehicle.fuel', 'vehicle.iat', 'vehicle.maf'].some(k => !!this.d[k]);
  }

  private v(k: string, unit = ''): string {
    const x = this.d[k] as string;
    return x ? (unit ? `${x} ${unit}` : x) : '—';
  }

  get rows(): { key: string; value: string; dsKey: string }[] {
    return [
      { key: this.i18n.text('gps.speed'),           value: this.v('vehicle.speed', 'km/h'), dsKey: 'vehicle.speed' },
      { key: this.i18n.text('vehicle.rpm'),      value: this.v('vehicle.rpm'),           dsKey: 'vehicle.rpm' },
      { key: this.i18n.text('vehicle.coolant'),    value: this.v('vehicle.coolant', '°C'), dsKey: 'vehicle.coolant' },
      { key: this.i18n.text('vehicle.throttle'),        value: this.v('vehicle.throttle', '%'), dsKey: 'vehicle.throttle' },
      { key: this.i18n.text('vehicle.load'),     value: this.v('vehicle.load', '%'),     dsKey: 'vehicle.load' },
      { key: this.i18n.text('vehicle.fuel'),      value: this.v('vehicle.fuel', '%'),     dsKey: 'vehicle.fuel' },
      { key: this.i18n.text('vehicle.iat'), value: this.v('vehicle.iat', '°C'),     dsKey: 'vehicle.iat' },
      { key: 'MAF',             value: this.v('vehicle.maf', 'g/s'),    dsKey: 'vehicle.maf' },
      { key: 'DTCs',            value: this.v('vehicle.dtc'),           dsKey: 'vehicle.dtc' },
    ];
  }

  constructor(private ds: DataStoreService, private i18n: I18nService) {}

  ngOnInit(): void {
    this.sub.add(
      this.ds.vehicle.poll(() => this.hasData ? 2000 : 10000)
        .subscribe(s => { if (s.data) this.d = s.data; }));
  }
  ngOnDestroy(): void { this.sub.unsubscribe(); }
}
