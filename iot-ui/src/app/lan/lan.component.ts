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

function countryList(): { code: string; name: string }[] {
  const names = (Intl as any).DisplayNames
    ? new (Intl as any).DisplayNames(['en'], { type: 'region' }) : null;
  const list = COUNTRY_CODES.map(code => ({ code, name: (names?.of(code) as string) || code }));
  list.sort((a, b) => a.name.localeCompare(b.name));
  return [{ code: '01', name: 'Not set (world safe)' }, ...list];
}

/// 0 (automatic), then 1 to 11 or 13 (the device's MaxApChannel).
function channelList(country: string): number[] {
  const top = ['01', 'CA', 'MX', 'TW', 'US'].includes(country) ? 11 : 13;
  return Array.from({ length: top + 1 }, (_, i) => i);
}

/// LAN (ESP32 only): the device's own access point, its settings and the
/// clients that have joined it. The uplinks are on the WAN pages.
/// Clarity clr-datagrid (Project Rule 4), 4-column form grid (Rule 5).
@Component({
  selector: 'app-lan',
  template: `
    <div class="page">
      <h3>LAN</h3>

      <h4>Device Name</h4>
      <p class="note">
        Opens this page by name, without knowing the device's address:
        <strong>http://{{ savedHostname || defaultHostname }}.local/</strong>
      </p>
      <div class="form-grid">
        <clr-input-container>
          <label>Host name</label>
          <input clrInput [disabled]="!isAdmin" [(ngModel)]="hostname" [placeholder]="defaultHostname" />
          <clr-control-helper>a-z, 0-9 and -, up to 63; empty: {{ defaultHostname }}</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="iot.hostname"></app-ds-hint></clr-control-helper>
        </clr-input-container>
      </div>
      <div *ngIf="isAdmin">
        <button type="button" class="btn btn-primary" [disabled]="saving || !loaded" (click)="saveHostname()">Save name</button>
      </div>

      <h4>Access Point</h4>
      <p class="note">
        The network the device hosts. Clients get addresses from its /24 and
        share the uplink. An address that is not private or that overlaps the
        uplink is refused. Turning it off disconnects its clients.
      </p>
      <div class="form-grid">
        <clr-checkbox-container>
          <label>Access Point</label>
          <clr-checkbox-wrapper>
            <input type="checkbox" clrCheckbox [disabled]="!isAdmin" [(ngModel)]="ap.enable" />
            <label>Enabled</label>
          </clr-checkbox-wrapper>
          <clr-control-helper *dsDebug><app-ds-hint key="services.net.router.enable"></app-ds-hint></clr-control-helper>
        </clr-checkbox-container>
        <clr-input-container>
          <label>Name (SSID)</label>
          <input clrInput [disabled]="!isAdmin" [(ngModel)]="ap.ssid" placeholder="iot-&lt;mac&gt;" />
          <clr-control-helper>Empty: iot-&lt;mac&gt;</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.ssid"></app-ds-hint></clr-control-helper>
        </clr-input-container>
        <clr-input-container>
          <label>Password</label>
          <input clrInput type="password" [disabled]="!isAdmin" [(ngModel)]="ap.psk" placeholder="unchanged" autocomplete="new-password" />
          <clr-control-helper>8–63 characters; empty: unchanged. Also protects the setup network iot-&lt;mac&gt;</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.psk"></app-ds-hint></clr-control-helper>
        </clr-input-container>
        <clr-input-container>
          <label>Address</label>
          <input clrInput [disabled]="!isAdmin" [(ngModel)]="ap.ip" placeholder="10.20.0.1" />
          <clr-control-helper>Device address; clients use the rest of its /24</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.ip"></app-ds-hint></clr-control-helper>
        </clr-input-container>
        <clr-select-container>
          <label>Web UI access</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="ap.access">
            <option value="lan">Access point only</option>
            <option value="all">Both sides</option>
          </select>
          <clr-control-helper>Who reaches this page while the access point is enabled</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="http.access"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <div></div>
        <div></div>
        <div></div>
      </div>
      <p class="note" *ngIf="isAdmin && loaded && !ap.enable">
        Saving with Enabled unticked turns router mode off: this network
        disappears. On a build with no Wi-Fi built in, the setup network
        iot-&lt;mac&gt; at 192.168.4.1 takes its place, with your password, or the
        generated one if you have set none. The name, password and address here
        are kept for when you enable it again.
      </p>
      <div *ngIf="isAdmin">
        <button type="button" class="btn btn-primary" [disabled]="saving || !loaded" (click)="requestSave()">{{ saving ? 'Saving…' : 'Save' }}</button>
        <button type="button" class="btn btn-outline" [disabled]="saving || !loaded" (click)="confirmReset = true">Reset to defaults</button>
      </div>

      <h4>Radio</h4>
      <p class="note">
        One radio serves this network and the uplink: less power also weakens
        the link to your router. While the device is joined to a network, the
        access point uses that network's channel.
      </p>
      <div class="form-grid">
        <clr-select-container>
          <label>Country</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="radio.country" (ngModelChange)="countryChanged()">
            <option *ngFor="let c of countries" [ngValue]="c.code">{{ c.name }}</option>
          </select>
          <clr-control-helper>Sets the legal channels and power limit</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.country"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container>
          <label>Transmit power</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="radio.power">
            <option *ngFor="let p of powers" [ngValue]="p">{{ p }} dBm{{ p === 20 ? ' (maximum)' : '' }}</option>
          </select>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.tx.power"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <clr-select-container>
          <label>Channel</label>
          <select clrSelect [disabled]="!isAdmin" [(ngModel)]="radio.channel">
            <option *ngFor="let c of channels" [ngValue]="c">{{ c || 'Automatic' }}</option>
          </select>
          <clr-control-helper>Clients rejoin after a change</clr-control-helper>
          <clr-control-helper *dsDebug><app-ds-hint key="wifi.ap.channel"></app-ds-hint></clr-control-helper>
        </clr-select-container>
        <div></div>
      </div>
      <div *ngIf="isAdmin">
        <button type="button" class="btn btn-primary" [disabled]="saving || !loaded" (click)="saveRadio()">Save radio</button>
      </div>

      <clr-modal [(clrModalOpen)]="confirmLockout">
        <h3 class="modal-title">Close this page to your network?</h3>
        <div class="modal-body">
          <p>With Web UI access set to Access point only, this page will answer
          the access point's clients and nobody else. If you are connected
          through your router, it stops responding as soon as you save.</p>
          <p>To carry on, join the access point and open
          <strong>{{ apUrl }}</strong>.</p>
          <p>To keep using it from your network, cancel and choose Both
          sides.</p>
        </div>
        <div class="modal-footer">
          <button type="button" class="btn btn-outline" (click)="confirmLockout = false">Cancel</button>
          <button type="button" class="btn btn-danger" (click)="save()">Save anyway</button>
        </div>
      </clr-modal>

      <clr-modal [(clrModalOpen)]="confirmReset">
        <h3 class="modal-title">Reset the access point?</h3>
        <div class="modal-body">
          <p>The name goes back to iot-&lt;mac&gt; and your password is removed, so
          the device's generated password applies again. It is shown only on the
          USB serial console when the device starts. The setup network uses it
          too.</p>
          <p>Everyone on the access point, including you if you are on it, is
          disconnected. Router mode and the address do not change.</p>
        </div>
        <div class="modal-footer">
          <button type="button" class="btn btn-outline" (click)="confirmReset = false">Cancel</button>
          <button type="button" class="btn btn-danger" (click)="reset()">Reset</button>
        </div>
      </clr-modal>

      <h4>Networks</h4>
      <clr-datagrid>
        <clr-dg-column>Name (SSID)</clr-dg-column>
        <clr-dg-column>Address</clr-dg-column>
        <clr-dg-column>Security</clr-dg-column>
        <clr-dg-column>Clients</clr-dg-column>
        <clr-dg-column>State</clr-dg-column>
        <clr-dg-row>
          <clr-dg-cell>{{ name }}</clr-dg-cell>
          <clr-dg-cell>{{ address }}</clr-dg-cell>
          <clr-dg-cell>WPA2-PSK</clr-dg-cell>
          <clr-dg-cell>{{ clients.length }}</clr-dg-cell>
          <clr-dg-cell><app-status-badge [label]="up ? 'up' : 'off'" [state]="up ? 'connected' : 'disconnected'"></app-status-badge></clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>1 network</clr-dg-footer>
      </clr-datagrid>

      <h4>Connected Clients <app-ds-hint *dsDebug key="wifi.ap.clients"></app-ds-hint></h4>
      <clr-datagrid>
        <clr-dg-column>MAC</clr-dg-column>
        <clr-dg-column>IP Address</clr-dg-column>
        <clr-dg-placeholder>No client has joined the access point.</clr-dg-placeholder>
        <clr-dg-row *clrDgItems="let c of clients">
          <clr-dg-cell>{{ c.mac }}</clr-dg-cell>
          <clr-dg-cell>{{ c.ip || '—' }}</clr-dg-cell>
        </clr-dg-row>
        <clr-dg-footer>{{ clients.length }} client{{ clients.length === 1 ? '' : 's' }}</clr-dg-footer>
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
  private apOnly = false;  // What is saved already limits the page to the AP.
  radio = { country: '01', power: 20, channel: 0 };
  powers = [20, 17, 14, 11, 8, 5, 2];
  channels = channelList('01');
  readonly countries = countryList();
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
              private session: SessionService, private toast: ToastService) {}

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
    this.apOnly = this.ap.enable && this.ap.access === 'lan';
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
        if (!r.ok) { this.toast.error(r.err || 'Save failed'); return; }
        const before = this.savedHostname || this.defaultHostname;
        this.hostname = this.savedHostname = name;
        this.toast.success('Device name saved');
        this.follow(before, name || this.defaultHostname);
      },
      error: () => { this.saving = false; this.toast.error('Save failed'); }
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
    this.toast.success(`Moving to ${base}; sign in again there`);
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
        if (!r.ok) { this.toast.error(r.err || 'Reset failed'); return; }
        this.ap.ssid = this.savedSsid = '';
        this.ap.psk = '';
        this.toast.success('Access point reset to defaults');
      },
      error: () => {
        this.saving = false;
        this.toast.error('No answer. If you were on this network it may have changed; join it again.');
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
        if (!r.ok) { this.toast.error(r.err || 'Save failed'); return; }
        this.toast.success('Radio settings saved');
      },
      error: () => {
        this.saving = false;
        this.toast.error('No answer. If you were on this network it may have changed; join it again.');
      }
    });
  }

  /// The address the page has once only the access point's clients get it.
  get apUrl(): string {
    return `${window.location.protocol}//${this.ap.ip.trim()}/`;
  }

  /// Asks first when the save would newly limit the page to the access point:
  /// whoever came through the router loses it.
  requestSave(): void {
    if (!this.apOnly && this.ap.enable && this.ap.access === 'lan') {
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
        if (!r.ok) { this.toast.error(r.err || 'Save failed'); return; }
        this.savedSsid = this.ap.ssid.trim();
        this.ap.psk = '';
        this.apOnly = this.ap.enable && this.ap.access === 'lan';
        this.toast.success('LAN config saved');
      },
      error: () => { this.saving = false; this.toast.error('Save failed'); }
    });
  }
}
