import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { HttpsvcService } from '../../common/httpsvc.service';
import { DataStoreService } from '../../common/datastore.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';
import { IfaceEntry, LanClient } from '../../common/app-globals';

/// The codes the device's Wi-Fi driver takes (core/config/radio_settings.cc).
const COUNTRY_CODES = ('AT AU BE BG BR CA CH CN CY CZ DE DK EE ES FI FR GB GR HK HR HU ' +
  'IE IN IS IT JP KR LI LT LU LV MT MX NL NO NZ PL PT RO SE SI SK TW US').split(' ');

function countryList(locale: string, notSet: string): { code: string; name: string }[] {
  const names = (Intl as any).DisplayNames
    ? new (Intl as any).DisplayNames([locale], { type: 'region' }) : null;
  const list = COUNTRY_CODES.map(code => ({ code, name: (names?.of(code) as string) || code }));
  list.sort((a, b) => a.name.localeCompare(b.name));
  return [{ code: '01', name: notSet }, ...list];
}

/// 0 (automatic), then 1 to 11 or 13 (the device's MaxApChannel).
function channelList(country: string): number[] {
  const top = ['01', 'CA', 'MX', 'TW', 'US'].includes(country) ? 11 : 13;
  return Array.from({ length: top + 1 }, (_, i) => i);
}

/// LAN (ESP32 only): the device's own access point, its settings and the
/// clients that have joined it. The uplinks are on the WAN pages.
/// Clarity clr-datagrid (Project Rule 4), 4-column form grid (Rule 5).
import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-lan',
  template: `
    <div class="page">
      <h3>{{ 'lan.title' | t }}</h3>

      <h4>{{ 'lan.deviceName' | t }}</h4>
      <p class="note">
        {{ 'lan.nameNote' | t }}
        <strong dir="ltr">http://{{ savedHostname || defaultHostname }}.local/</strong>
      </p>
      <div class="form-grid">
        <clr-input-container>
          <label>{{ 'lan.hostName' | t }}</label>
          <input clrInput [disabled]="!isAdmin" [(ngModel)]="hostname" [placeholder]="defaultHostname" />
          <clr-control-helper>{{ 'lan.hostHelp' | t: { name: defaultHostname } }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="iot.hostname"></app-ds-hint></clr-control-helper>
        </clr-input-container>
      </div>
      <div *ngIf="isAdmin">
        <button type="button" class="btn btn-primary" [disabled]="saving || !loaded" (click)="saveHostname()">{{ 'lan.saveName' | t }}</button>
      </div>

      <h4>{{ 'lan.ap' | t }}</h4>
      <p class="note">{{ 'lan.apNote' | t }}</p>
      <div class="form-grid">
        <clr-checkbox-container>
          <label>{{ 'lan.ap' | t }}</label>
          <clr-checkbox-wrapper>
            <input type="checkbox" clrCheckbox [disabled]="!isAdmin" [(ngModel)]="ap.enable" />
            <label>{{ 'lan.enabled' | t }}</label>
          </clr-checkbox-wrapper>
          <clr-control-helper *dsDebug><app-ds-hint key="services.net.router.enable"></app-ds-hint></clr-control-helper>
        </clr-checkbox-container>
        <clr-input-container>
          <label>{{ 'lan.ssid' | t }}</label>
          <input clrInput [disabled]="!isAdmin" [(ngModel)]="ap.ssid" placeholder="iot-&lt;mac&gt;" />
          <clr-control-helper>{{ 'lan.emptyMac' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.ssid"></app-ds-hint></clr-control-helper>
        </clr-input-container>
        <clr-input-container>
          <label>{{ 'lan.password' | t }}</label>
          <input clrInput type="password" [disabled]="!isAdmin" [(ngModel)]="ap.psk" [placeholder]="'lan.unchanged' | t" autocomplete="new-password" />
          <clr-control-helper>{{ 'lan.pskHelp' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.psk"></app-ds-hint></clr-control-helper>
        </clr-input-container>
        <clr-input-container>
          <label>{{ 'lan.address' | t }}</label>
          <input clrInput [disabled]="!isAdmin" [(ngModel)]="ap.ip" placeholder="10.20.0.1" />
          <clr-control-helper>{{ 'lan.addressHelp' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.ip"></app-ds-hint></clr-control-helper>
        </clr-input-container>
        <clr-select-container>
          <label>{{ 'lan.webAccess' | t }}</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="ap.access">
            <option value="lan">{{ 'lan.apOnly' | t }}</option>
            <option value="wan">{{ 'lan.wanOnly' | t }}</option>
            <option value="all">{{ 'lan.bothSides' | t }}</option>
          </select>
          <clr-control-helper>{{ 'lan.webAccessHelp' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="http.access"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <div></div>
        <div></div>
        <div></div>
      </div>
      <p class="note" *ngIf="isAdmin && loaded && !ap.enable">{{ 'lan.offNote' | t }}</p>
      <div *ngIf="isAdmin">
        <button type="button" class="btn btn-primary" [disabled]="saving || !loaded" (click)="requestSave()">{{ (saving ? 'common.saving' : 'common.save') | t }}</button>
        <button type="button" class="btn btn-outline" [disabled]="saving || !loaded" (click)="confirmReset = true">{{ 'lan.resetDefaults' | t }}</button>
      </div>

      <h4>{{ 'lan.radio' | t }}</h4>
      <p class="note">{{ 'lan.radioNote' | t }}</p>
      <div class="form-grid">
        <clr-select-container>
          <label>{{ 'lan.country' | t }}</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="radio.country" (ngModelChange)="countryChanged()">
            <option *ngFor="let c of countries" [ngValue]="c.code">{{ c.name }}</option>
          </select>
          <clr-control-helper>{{ 'lan.countryHelp' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.country"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container>
          <label>{{ 'lan.txPower' | t }}</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="radio.power">
            <option *ngFor="let p of powers" [ngValue]="p">{{ p }} dBm{{ p === 20 ? ' (' + ('lan.maximum' | t) + ')' : '' }}</option>
          </select>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.tx.power"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container>
          <label>{{ 'lan.channel' | t }}</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="radio.channel">
            <option *ngFor="let c of channels" [ngValue]="c">{{ c || ('cellcfg.auto' | t) }}</option>
          </select>
          <clr-control-helper>{{ 'lan.channelHelp' | t }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.channel"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <div></div>
      </div>
      <div *ngIf="isAdmin">
        <button type="button" class="btn btn-primary" [disabled]="saving || !loaded" (click)="saveRadio()">{{ 'lan.saveRadio' | t }}</button>
      </div>

      <clr-modal [(clrModalOpen)]="confirmLockout">
        <h3 class="modal-title">{{ (ap.access === 'wan' ? 'lan.lockoutWanTitle' : 'lan.lockoutTitle') | t }}</h3>
        <div class="modal-body">
          <ng-container *ngIf="ap.access !== 'wan'">
            <p>{{ 'lan.lockout1' | t }}</p>
            <p>{{ 'lan.lockoutOpen' | t }} <strong>{{ apUrl }}</strong></p>
            <p>{{ 'lan.lockoutKeep' | t }}</p>
          </ng-container>
          <ng-container *ngIf="ap.access === 'wan'">
            <p>{{ 'lan.lockoutWan' | t }}</p>
            <p>{{ 'lan.lockoutWanKeep' | t }}</p>
          </ng-container>
        </div>
        <div class="modal-footer">
          <button type="button" class="btn btn-outline" (click)="confirmLockout = false">{{ 'common.cancel' | t }}</button>
          <button type="button" class="btn btn-danger" (click)="save()">{{ 'lan.saveAnyway' | t }}</button>
        </div>
      </clr-modal>

      <clr-modal [(clrModalOpen)]="confirmReset">
        <h3 class="modal-title">{{ 'lan.resetTitle' | t }}</h3>
        <div class="modal-body">
          <p>{{ 'lan.reset1' | t }}</p>
          <p>{{ 'lan.reset2' | t }}</p>
        </div>
        <div class="modal-footer">
          <button type="button" class="btn btn-outline" (click)="confirmReset = false">{{ 'common.cancel' | t }}</button>
          <button type="button" class="btn btn-danger" (click)="reset()">{{ 'common.reset' | t }}</button>
        </div>
      </clr-modal>

      <h4>{{ 'lan.networks' | t }}</h4>
      <clr-datagrid>
        <clr-dg-column>{{ 'lan.ssid' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'lan.address' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'lan.securityCol' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'lan.clients' | t }}</clr-dg-column>
        <clr-dg-column>{{ 'vpn.state' | t }}</clr-dg-column>
        <clr-dg-row>
          <clr-dg-cell>{{ name }}</clr-dg-cell>
          <clr-dg-cell>{{ address }}</clr-dg-cell>
          <clr-dg-cell>WPA2-PSK</clr-dg-cell>
          <clr-dg-cell>{{ clients.length }}</clr-dg-cell>
          <clr-dg-cell><app-status-badge [label]="(up ? 'lan.up' : 'lan.off') | t" [state]="up ? 'connected' : 'disconnected'"></app-status-badge></clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>{{ 'lan.oneNetwork' | t }}</clr-dg-footer>
      </clr-datagrid>

      <h4>{{ 'lan.connected' | t }} <app-ds-hint *dsDebug key="wifi.ap.clients"></app-ds-hint></h4>
      <clr-datagrid>
        <clr-dg-column>MAC</clr-dg-column>
        <clr-dg-column>{{ 'cell.ip' | t }}</clr-dg-column>
        <clr-dg-placeholder>{{ 'lan.noClients' | t }}</clr-dg-placeholder>
        <clr-dg-row *clrDgItems="let c of clients">
          <clr-dg-cell>{{ c.mac }}</clr-dg-cell>
          <clr-dg-cell>{{ c.ip || '—' }}</clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>{{ (clients.length === 1 ? 'count.client.one' : 'count.client.many') | t: { n: clients.length } }}</clr-dg-footer>
      </clr-datagrid>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 20px 0; }
    h4 { margin-top: 24px; }
    .note { margin: 0 0 12px 0; color: #666; }
  `]
})
export class LanComponent implements OnInit, OnDestroy {
  // The key is write-only, so a blank password means unchanged.
  ap = { enable: false, ip: '10.20.0.1', ssid: '', psk: '', access: 'lan' };
  confirmLockout = false;
  private savedSide = 'all';  // Who the saved settings let in.
  radio = { country: '01', power: 20, channel: 0 };
  powers = [20, 17, 14, 11, 8, 5, 2];
  channels = channelList('01');
  private countryCache: { code: string; name: string }[] = [];
  private countryLocale = '';
  get countries(): { code: string; name: string }[] {
    const locale = this.i18n.language.locale;
    if (locale !== this.countryLocale) {
      this.countryLocale = locale;
      this.countryCache = countryList(locale, this.i18n.text('lan.countryNotSet'));
    }
    return this.countryCache;
  }
  loaded = false;   // Saving before the values are read would overwrite them.
  saving = false;
  confirmReset = false;
  clients: LanClient[] = [];
  up = false;
  address = '—';
  hostname = '';
  savedHostname = '';
  private serial = '';
  private apMac = '';
  private savedSsid = '';
  private sub = new Subscription();

  get isAdmin(): boolean { return this.session.isAdmin; }

  /// The name the access point goes by: the saved one, else "iot-<mac>".
  get name(): string {
    if (this.savedSsid) return this.savedSsid;
    return this.apMac ? 'iot-' + this.apMac.split(':').slice(3).join('') : 'iot-<mac>';
  }

  /// The device's rule for an empty host name (core/mdns HostLabel).
  get defaultHostname(): string {
    if (!this.serial) return 'iot-<mac>';
    const label = this.serial.toLowerCase().replace(/[^a-z0-9]+/g, '-');
    return ('iot-' + label.replace(/^-/, '')).slice(0, 63).replace(/-+$/, '');
  }

  constructor(private http: HttpsvcService, private ds: DataStoreService,
              private session: SessionService, private toast: ToastService, private i18n: I18nService) {}

  ngOnInit(): void {
    const keys = ['services.net.router.enable', 'wifi.ap.ip', 'wifi.ap.ssid',
                  'iot.hostname', 'iot.serial', 'http.access', 'wifi.country',
                  'wifi.tx.power', 'wifi.ap.channel'];
    // Read at sign-in and updated by ds.write, so normally nothing is fetched.
    if (keys.every(k => this.ds.has(k))) {
      this.fill(this.ds.snapshot());
    } else {
      this.http.dbGet(keys).subscribe({
        next: (r) => { if (r.ok && r.data) this.fill(r.data as Record<string, unknown>); }
      });
    }
    this.sub.add(this.ds.observeStatus().subscribe((s) => {
      this.clients = this.list<LanClient>(s.lan?.clients);
      const ap = this.list<IfaceEntry>(s.routing?.ifaces).find(i => i.name === 'ap0');
      this.up = ap?.state === 'UP';
      this.address = ap?.ip || '—';
      this.apMac = ap?.mac || this.apMac;
    }));
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }

  private fill(d: Record<string, unknown>): void {
    this.ap.enable = d['services.net.router.enable'] === true;
    this.ap.ip = (d['wifi.ap.ip'] as string) || this.ap.ip;
    this.ap.access = (d['http.access'] as string) || 'lan';
    this.savedSide = this.side;
    this.ap.ssid = this.savedSsid = (d['wifi.ap.ssid'] as string) || '';
    this.hostname = this.savedHostname = (d['iot.hostname'] as string) || '';
    this.serial = (d['iot.serial'] as string) || '';
    this.radio.power = Number(d['wifi.tx.power'] ?? 20);
    this.radio.channel = Number(d['wifi.ap.channel'] ?? 0);
    this.radio.country = (d['wifi.country'] as string) || '01';
    this.countryChanged();
    // A value set through the API still has to show in the list.
    if (!this.powers.includes(this.radio.power)) {
      this.powers = [...this.powers, this.radio.power].sort((a, b) => b - a);
    }
    this.loaded = true;
  }

  private list<T>(value: unknown): T[] {
    try {
      const parsed = typeof value === 'string' ? JSON.parse(value) : value;
      return Array.isArray(parsed) ? parsed : [];
    } catch { return []; }
  }

  /// Saved apart from the access point, so naming the device disconnects nobody.
  saveHostname(): void {
    const name = this.hostname.trim();
    this.saving = true;
    this.ds.write([{ key: 'iot.hostname', value: name }]).subscribe({
      next: (r) => {
        this.saving = false;
        if (!r.ok) { this.toast.error(r.err || this.i18n.text('common.saveFailed')); return; }
        const before = this.savedHostname || this.defaultHostname;
        this.hostname = this.savedHostname = name;
        this.toast.success(this.i18n.text('lan.nameSaved'));
        this.follow(before, name || this.defaultHostname);
      },
      error: () => { this.saving = false; this.toast.error(this.i18n.text('common.saveFailed')); }
    });
  }

  /// The old .local name stops working, so a page opened by it moves to the new
  /// one. A page opened by address stays: it still works, and not every client
  /// resolves .local.
  private follow(before: string, after: string): void {
    const at = window.location;
    if (before === after || after.includes('<')) return;
    if (at.hostname.toLowerCase() !== `${before}.local`) return;
    const port = at.port ? `:${at.port}` : '';
    const base = `${at.protocol}//${after}.local${port}`;
    this.toast.success(this.i18n.text('lan.moving', { url: base }));
    // The device takes a few seconds to announce the new name.
    const go = (triesLeft: number) => setTimeout(() => {
      fetch(base, { mode: 'no-cors', cache: 'no-store' }).then(
        () => at.assign(base + at.pathname),
        () => triesLeft > 0 ? go(triesLeft - 1) : at.assign(base + at.pathname));
    }, 2000);
    go(10);
  }

  /// Clears the name and password; an empty password means the generated one.
  reset(): void {
    this.confirmReset = false;
    this.saving = true;
    this.ds.write([
      { key: 'wifi.ap.ssid', value: '' },
      { key: 'wifi.ap.psk', value: '' },
    ]).subscribe({
      next: (r) => {
        this.saving = false;
        if (!r.ok) { this.toast.error(r.err || this.i18n.text('lan.resetFailed')); return; }
        this.ap.ssid = this.savedSsid = '';
        this.ap.psk = '';
        this.toast.success(this.i18n.text('lan.resetDone'));
      },
      error: () => {
        this.saving = false;
        this.toast.error(this.i18n.text('lan.noAnswer'));
      }
    });
  }

  countryChanged(): void {
    this.channels = channelList(this.radio.country);
    if (!this.channels.includes(this.radio.channel)) this.radio.channel = 0;
  }

  saveRadio(): void {
    this.saving = true;
    this.ds.write([
      { key: 'wifi.country', value: this.radio.country },
      { key: 'wifi.tx.power', value: this.radio.power },
      { key: 'wifi.ap.channel', value: this.radio.channel },
    ]).subscribe({
      next: (r) => {
        this.saving = false;
        if (!r.ok) { this.toast.error(r.err || this.i18n.text('common.saveFailed')); return; }
        this.toast.success(this.i18n.text('lan.radioSaved'));
      },
      error: () => {
        this.saving = false;
        this.toast.error(this.i18n.text('lan.noAnswer'));
      }
    });
  }

  /// The address the page has once only the access point's clients get it.
  get apUrl(): string {
    return `${window.location.protocol}//${this.ap.ip.trim()}/`;
  }

  /// Whose connections the form's settings would take.
  private get side(): string { return this.ap.enable ? this.ap.access : 'all'; }

  /// Asks first when the save would newly shut one side out: whoever is on it
  /// loses the page.
  requestSave(): void {
    if (this.side !== 'all' && this.side !== this.savedSide) {
      this.confirmLockout = true;
      return;
    }
    this.save();
  }

  save(): void {
    this.confirmLockout = false;
    this.saving = true;
    const settings: { key: string; value: unknown }[] = [
      { key: 'services.net.router.enable', value: this.ap.enable },
      { key: 'wifi.ap.ip', value: this.ap.ip.trim() },
      { key: 'wifi.ap.ssid', value: this.ap.ssid.trim() },
      { key: 'http.access', value: this.ap.access },
    ];
    if (this.ap.psk) settings.push({ key: 'wifi.ap.psk', value: this.ap.psk });
    this.ds.write(settings).subscribe({
      next: (r) => {
        this.saving = false;
        if (!r.ok) { this.toast.error(r.err || this.i18n.text('common.saveFailed')); return; }
        this.savedSsid = this.ap.ssid.trim();
        this.ap.psk = '';
        this.savedSide = this.side;
        this.toast.success(this.i18n.text('lan.saved'));
      },
      error: () => { this.saving = false; this.toast.error(this.i18n.text('common.saveFailed')); }
    });
  }
}
