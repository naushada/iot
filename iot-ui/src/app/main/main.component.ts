import { Component, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { Router } from '@angular/router';
import { HttpsvcService } from '../../common/httpsvc.service';
import { SessionService } from '../../common/session.service';
import { PubSubService } from '../../common/pubsubsvc.service';
import { ThemeService } from '../../common/theme.service';
import { DebugService } from '../../common/debug.service';
import { DataStoreService } from '../../common/datastore.service';
import { NavOrderService } from '../../common/nav-order.service';
import { I18nService } from '../../common/i18n/i18n.service';
import { TextKey } from '../../common/i18n/en';
import { environment } from '../../environments/environment';
import { StatusSnapshot, fmtDuration } from '../../common/app-globals';
import { ICONS } from '../../common/icons';

@Component({
  selector: 'app-main',
  templateUrl: './main.component.html',
  styleUrls: ['./main.component.scss']
})
export class MainComponent implements OnDestroy {
  readonly icons = ICONS;
  private statusSub?: Subscription;
  selectedMenu = 'dashboard';
  /// The ESP32 updates its whole firmware, not packages.
  readonly esp32 = (environment as { device?: string }).device === 'esp32';
  selectedSubNav = '';      // active in-page tab within the section ('' = first)
  private readonly now = new Date();
  get today(): string {
    return this.now.toLocaleDateString(this.i18n.language.locale, {
      weekday: 'short', year: 'numeric', month: 'short', day: 'numeric'
    });
  }

  status: StatusSnapshot | null = null;

  // Flat sidebar nav items. Sections with sub-pages (VPN, WAN, Sensors,
  // Routing, LwM2M, Services, Advanced) render an in-page tab bar
  // (app-*-submenu) at the top of their content — same pattern as cloud-ui.
  // Canonical sidebar order (the reset target). The displayed `menus` is
  // reordered by the per-browser saved order in ngOnInit and on drag.
  private readonly DEFAULT_MENUS: { id: string; label: TextKey; svg: string }[] = [
    { id: 'dashboard', label: 'nav.dashboard', svg: ICONS.dashboard },
    { id: 'vpn',       label: 'nav.vpn',       svg: ICONS.vpn },
    { id: 'http',      label: 'nav.http',      svg: ICONS.http },
    { id: 'wan',       label: 'nav.wan',       svg: ICONS.wan },
    { id: 'lan',       label: 'nav.lan',       svg: ICONS.lan },
    { id: 'sensors',   label: 'nav.sensors',   svg: ICONS.sensor },
    { id: 'vehicle',   label: 'nav.vehicle',   svg: ICONS.vehicle },
    { id: 'mqtt',      label: 'nav.mqtt',      svg: ICONS.mqtt },
    { id: 'ddns',      label: 'nav.ddns',      svg: ICONS.ddns },
    { id: 'routing',   label: 'nav.routing',   svg: ICONS.routing },
    { id: 'lwm2m',     label: 'nav.lwm2m',     svg: ICONS.lwm2m },
    { id: 'services',  label: 'nav.services',  svg: ICONS.services },
    { id: 'logs',      label: 'nav.logs',      svg: ICONS.logs },
    { id: 'users',     label: 'nav.users',     svg: ICONS.users },
    { id: 'software',  label: 'nav.software',  svg: ICONS.software },
    { id: 'system',    label: 'nav.system',    svg: ICONS.system },
    { id: 'containers',label: 'nav.containers',svg: ICONS.containers },
    { id: 'shell',     label: 'nav.shell',  svg: ICONS.terminal },
    { id: 'advanced',  label: 'nav.advanced',  svg: ICONS.advanced },
  ];
  menus = [...this.DEFAULT_MENUS];
  dragId = '';   // id of the menu being dragged ('' = none)

  version = '';                         // running release (iot.version)
  serial = '';                          // device serial (iot.serial)
  shellEnabled = false;                 // http.shell.enabled (gates Terminal)

  get isAdmin(): boolean { return this.session.isAdmin; }
  get accessLabel(): string { return this.session.access; }

  // Terminal is a remote shell (runs as the iot-httpd service user, not root):
  // only surface it to Admins when the operator has switched on
  // http.shell.enabled. Containers run as root, so that page is Admin-only too.
  // Everything else is always shown (each page enforces its own access).
  get navMenus() {
    return this.menus.filter(m =>
      !environment.hiddenMenus.includes(m.id) &&
      (m.id !== 'shell' || (this.shellEnabled && this.isAdmin)) &&
      (m.id !== 'containers' || this.isAdmin));
  }

  constructor(
    private http: HttpsvcService,
    private session: SessionService,
    private router: Router,
    private pubsub: PubSubService,
    public theme: ThemeService,
    public debug: DebugService,
    private ds: DataStoreService,
    private navOrder: NavOrderService,
    private i18n: I18nService
  ) {
    this.theme.init();
    this.debug.init();
  }

  ngOnInit(): void {
    // Apply the per-browser saved sidebar order (new pages append).
    this.menus = this.navOrder.apply([...this.DEFAULT_MENUS]);
    // Authenticated shell: warm the shared data-store cache once so every
    // config page paints instantly, and start watching for live changes.
    this.ds.prefetchAll();
    this.ds.startWatch();
    // The top bar follows the shared status long-poll, so a change on the
    // device (LwM2M registering, the uplink) shows without a reload.
    this.statusSub = this.ds.observeStatus().subscribe((s) => { this.status = s; });
    this.refreshStatus();
    // Running release version (written to ds by iot-httpd at startup).
    this.http.dbGet(['iot.version', 'iot.serial']).subscribe({
      next: (r) => {
        if (!r.ok || !r.data) return;
        const d = r.data as Record<string, unknown>;
        this.version = String(d['iot.version'] || '');
        this.serial = String(d['iot.serial'] || '');
      }
    });
    // Commissioning can set the serial while the page is open.
    this.ds.observe('iot.serial').subscribe((v) => { if (v) this.serial = String(v); });
    // Terminal availability: observe http.shell.enabled off the shared store
    // (prefetched in ALL_KEYS) so toggling it on the HTTP Config page shows /
    // hides the Terminal sidebar item live, without a reload.
    this.ds.observe('http.shell.enabled').subscribe((v) => {
      this.shellEnabled = v === true || v === 'true';
    });
  }

  ngOnDestroy(): void { this.statusSub?.unsubscribe(); }

  onMenuSelect(menuId: string): void {
    this.selectedMenu = menuId;
    // A section whose first tab is hidden on this device opens on its next one.
    this.selectedSubNav = (menuId === 'sensors' && environment.hiddenTabs.includes('env')) ? 'gps' : '';
    this.pubsub.publish('menu', menuId);
  }

  // ── Drag-to-reorder the sidebar (HTML5 DnD; persisted per browser). Keyed by
  //    id (not index) so it works against the filtered `navMenus` view. ──
  onDragStart(id: string): void { this.dragId = id; }
  onDragOver(e: DragEvent, overId: string): void {
    e.preventDefault();                        // allow the drop
    if (!this.dragId || this.dragId === overId) return;
    const from = this.menus.findIndex(m => m.id === this.dragId);
    const to   = this.menus.findIndex(m => m.id === overId);
    if (from < 0 || to < 0) return;
    const [moved] = this.menus.splice(from, 1);
    this.menus.splice(to, 0, moved);           // live reorder; navMenus reflects it
  }
  onDragEnd(): void {
    if (!this.dragId) return;
    this.dragId = '';
    this.navOrder.save(this.menus.map(m => m.id));
  }
  resetNav(): void {
    this.navOrder.reset();
    this.menus = [...this.DEFAULT_MENUS];
  }

  onSubNavSelect(item: string): void {
    this.selectedSubNav = item;
    this.pubsub.publish('subnav', { menu: this.selectedMenu, item });
  }

  refreshStatus(): void {
    this.http.getStatus().subscribe({
      next: (s) => {
        this.status = s;
        this.pubsub.publish('status', s);
      }
    });
  }

  onLogout(): void {
    this.ds.stop();
    this.http.logout().subscribe({
      next: () => {
        this.session.clear();
        this.router.navigate(['/login']);
      },
      error: () => {
        this.session.clear();
        this.router.navigate(['/login']);
      }
    });
  }

  // Quick status helpers
  get vpnState(): string { return this.status?.vpn?.state || 'unknown'; }
  get wifiState(): string { return this.status?.wifi?.state || 'unknown'; }
  // LwM2M connection lifecycle (iot.conn.state → status.lwm2m.conn_state):
  // bootstrapping → bootstrapped → dm-connecting → dm-connected → registered.
  // The raw token is already concise enough for the live bar; map it to a
  // status-badge colour the same way the dashboard tile does.
  get lwm2mState(): string { return this.status?.lwm2m?.conn_state || 'idle'; }
  get lwm2mBadgeState(): string {
    const s = this.status?.lwm2m?.conn_state;
    if (s === 'registered') return 'connected';
    if (!s || s === 'idle' || s === 'failed') return 'disconnected';
    return 'starting';   // bootstrapping / bootstrapped / dm-* in progress
  }
  get wanIface(): string { return this.status?.wan?.active_iface || '-'; }
  /// Host uptime since boot (status.device.uptime_sec), humanised. Empty on
  /// older firmware that doesn't publish it → the top-bar stat hides via *ngIf.
  get deviceUptime(): string {
    const u = this.status?.device?.uptime_sec;
    return (u && u > 0) ? fmtDuration(u) : '';
  }
  get serviceCount(): number {
    if (!this.status?.services) return 0;
    let n = 0;
    for (const s of Object.values(this.status.services)) {
      if (s?.state === 'running') n++;
    }
    return n;
  }
}
