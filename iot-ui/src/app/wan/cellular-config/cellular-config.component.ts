import { Component, OnInit, OnDestroy } from '@angular/core';
import { FormBuilder, FormGroup } from '@angular/forms';
import { Subscription } from 'rxjs';
import { DataStoreService } from '../../../common/datastore.service';
import { SessionService } from '../../../common/session.service';
import { ToastService } from '../../../common/toast.service';

/// Cellular modem (mangOH WP) configuration — APN + serial ports + poll cadence.
/// The cellular-client daemon reads these cell.* keys at startup. Partial
/// auto-detect: the daemon defaults modem.tty to /dev/ttyUSB2 and can read GPS
/// over the NMEA tty, but the APN (and which ttyUSB is AT vs NMEA) is operator-
/// supplied — hence this form. Clarity .form-grid (Project Rule 5, 4-col).
import { I18nService } from '../../../common/i18n/i18n.service';

@Component({
  selector: 'app-cellular-config',
  template: `
    <div class="page">
      <h3>{{ 'cellcfg.title' | t }}</h3>
      <p class="hint">
        {{ 'cellcfg.hint1' | t }} <code>AT</code>→<code>OK</code>{{ 'cellcfg.hint2' | t }}
      </p>

      <form [formGroup]="form" (ngSubmit)="save()" *ngIf="!loading">
        <div class="form-grid">
          <clr-input-container>
            <label>APN</label>
            <input clrInput [disabled]="!isAdmin" formControlName="apn"
                   placeholder="internet" />
            <clr-control-helper>{{ 'cellcfg.apnHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.apn"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'cellcfg.atTty' | t }}</label>
            <input clrInput [disabled]="!isAdmin" formControlName="modemTty"
                   placeholder="/dev/ttyUSB2" />
            <clr-control-helper>{{ 'cellcfg.atHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.modem.tty"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'cellcfg.gpsTty' | t }}</label>
            <input clrInput [disabled]="!isAdmin" formControlName="gpsTty"
                   placeholder="/dev/ttyUSB1" />
            <clr-control-helper>{{ 'cellcfg.gpsHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.gps.tty"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'common.pollInterval' | t }}</label>
            <input clrInput [disabled]="!isAdmin" type="number" min="5" max="3600"
                   formControlName="pollSec" />
            <clr-control-helper>{{ 'cellcfg.pollHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.poll.interval.sec"></app-ds-hint></clr-control-helper>
          </clr-input-container>
        </div>

        <div class="form-grid">
          <clr-select-container>
            <label>{{ 'cellcfg.rat' | t }}</label>
            <select clrSelect [disabled]="!isAdmin" formControlName="rat">
              <option value="">{{ 'cellcfg.unchanged' | t }}</option>
              <option value="auto">{{ 'cellcfg.auto' | t }}</option>
              <option value="gsm">{{ 'cellcfg.gsm' | t }}</option>
              <option value="umts">{{ 'cellcfg.umts' | t }}</option>
              <option value="lte">{{ 'cellcfg.lte' | t }}</option>
              <option value="gsm+lte">GSM + LTE</option>
              <option value="gsm+umts+lte">GSM + UMTS + LTE</option>
            </select>
            <clr-control-helper>{{ 'cellcfg.ratHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.rat"></app-ds-hint></clr-control-helper>
          </clr-select-container>
          <clr-checkbox-container>
            <label>GNSS</label>
            <clr-checkbox-wrapper>
              <input type="checkbox" clrCheckbox [disabled]="!isAdmin"
                     formControlName="gpsEnable" />
              <label>{{ 'cellcfg.enableGps' | t }}</label>
            </clr-checkbox-wrapper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.gps.enable"></app-ds-hint></clr-control-helper>
          </clr-checkbox-container>
          <clr-checkbox-container>
            <label>SMS</label>
            <clr-checkbox-wrapper>
              <input type="checkbox" clrCheckbox [disabled]="!isAdmin"
                     formControlName="smsEnable" />
              <label>{{ 'cellcfg.receiveSms' | t }}</label>
            </clr-checkbox-wrapper>
            <clr-control-helper *dsDebug><app-ds-hint key="sms.enable"></app-ds-hint></clr-control-helper>
          </clr-checkbox-container>
          <clr-input-container>
            <label>{{ 'cellcfg.cid' | t }}</label>
            <input clrInput [disabled]="!isAdmin" type="number" min="1" max="16"
                   formControlName="apnCid" />
            <clr-control-helper>
              {{ 'cellcfg.cidHelp' | t }}
            </clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="cell.apn.cid"></app-ds-hint></clr-control-helper>
          </clr-input-container>
        </div>

        <h4>{{ 'smsctl.title' | t }}</h4>
        <div class="gate" *ngIf="!modemReady">
          <clr-icon shape="disconnect"></clr-icon>
          <span>
            {{ 'smsctl.gate1' | t }} <em>{{ 'smsctl.and' | t }}</em> {{ 'smsctl.gate2' | t }}
            <strong>{{ cellState || ('cell.absent' | t) }}</strong>{{ 'smsctl.gate3' | t }} <code>registered</code> / <code>connected</code>.
          </span>
        </div>
        <p class="hint">
          {{ 'smsctl.hint1' | t }} <code>IOT LOGIN &lt;user&gt; &lt;password&gt;</code>{{ 'smsctl.then' | t }}
          <code>IOT STATUS</code> / <code>IOT WIFI "&lt;ssid&gt;" "&lt;psk&gt;"</code> /
          <code>IOT APN &lt;apn&gt;</code> / <code>IOT RADIO RESTART</code> /
          <code>IOT REBOOT</code> / <code>IOT FACTORY-RESET</code>.
          <strong>{{ 'smsctl.plain' | t }}</strong> {{ 'smsctl.hint2' | t }}
        </p>
        <div class="form-grid">
          <clr-checkbox-container>
            <label>{{ 'smsctl.label' | t }}</label>
            <clr-checkbox-wrapper>
              <input type="checkbox" clrCheckbox formControlName="smsctlEnabled" />
              <label>{{ 'smsctl.accept' | t }}</label>
            </clr-checkbox-wrapper>
            <clr-control-helper *dsDebug><app-ds-hint key="smsctl.enabled"></app-ds-hint></clr-control-helper>
          </clr-checkbox-container>
          <clr-input-container>
            <label>{{ 'smsctl.numbers' | t }}</label>
            <input clrInput formControlName="smsctlAllowed"
                   [placeholder]="modemReady ? 'e.g. +919096383701,+4915112345678' : ''" />
            <clr-control-helper>{{ 'smsctl.numbersHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="smsctl.allowed.numbers"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'smsctl.ttl' | t }}</label>
            <input clrInput type="number" min="60" max="86400"
                   formControlName="smsctlTtl" />
            <clr-control-helper>{{ 'smsctl.ttlHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="smsctl.session.ttl.sec"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'smsctl.lockout' | t }}</label>
            <input clrInput type="number" min="1" max="20"
                   formControlName="smsctlFailures" />
            <clr-control-helper>{{ 'smsctl.lockoutHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="smsctl.lockout.failures"></app-ds-hint></clr-control-helper>
          </clr-input-container>
        </div>

        <div style="margin-top:24px;">
          <button type="submit" class="btn btn-primary" [disabled]="saving || !isAdmin">
            {{ (saving ? 'common.saving' : 'common.save') | t }}
          </button>
        </div>
      </form>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 12px 0; }
    h4 { font-size: 14px; font-weight: 600; color: #333; margin: 28px 0 6px 0; }
    .hint { color: #888; font-size: 13px; margin: 0 0 20px 0; }
    .gate { display: flex; align-items: flex-start; gap: 6px; margin: 0 0 12px 0;
            padding: 8px 12px; border-radius: 4px; font-size: 13px; line-height: 1.5;
            color: #8a6d3b; background: #fcf8e3; border: 1px solid #faebcc; }
    /* The message is one flex item; without the wrapping span each inline
       tag (em/strong/code) would become its own item and break the sentence. */
    .gate clr-icon { flex: none; margin-top: 2px; }
    code { background: #eef2f7; padding: 0 4px; border-radius: 3px; }
  `]
})
export class CellularConfigComponent implements OnInit, OnDestroy {
  form: FormGroup;
  loading = true;
  saving = false;
  /// Live modem lifecycle (cell.state), off the shared /status stream.
  cellState = '';
  private sub = new Subscription();
  private readonly KEYS = [
    'cell.apn', 'cell.apn.cid', 'cell.modem.tty', 'cell.gps.tty',
    'cell.poll.interval.sec', 'cell.gps.enable', 'cell.rat', 'sms.enable',
    'smsctl.enabled', 'smsctl.allowed.numbers', 'smsctl.session.ttl.sec',
    'smsctl.lockout.failures',
  ];

  get isAdmin(): boolean { return this.session.canEdit; }

  /// SMS control is only meaningful when the modem is enumerated AND on the
  /// network: the device's only inbound channel for these commands is MT-SMS,
  /// which needs registration. Offering the fields on a device with no modem
  /// (or one that never registered) invites an operator to "enable" a feature
  /// that silently cannot work.
  get modemReady(): boolean {
    return this.cellState === 'registered' || this.cellState === 'connected';
  }

  constructor(fb: FormBuilder,
              private session: SessionService,
              private toast: ToastService,
              private ds: DataStoreService, private i18n: I18nService) {
    this.form = fb.group({
      apn:       [''],
      apnCid:    [1],
      modemTty:  ['/dev/ttyUSB2'],
      gpsTty:    [''],
      pollSec:   [30],
      gpsEnable: [true],
      rat:       [''],
      smsEnable: [false],
      smsctlEnabled:  [false],
      smsctlAllowed:  [''],
      smsctlTtl:      [600],
      smsctlFailures: [5],
    });
  }

  /// Controls the modem gate gets to lock. Reactive forms IGNORE a [disabled]
  /// binding on a formControlName element (FormControlName eats it as an @Input
  /// and only logs a warning), so the gate has to be driven through the control
  /// API or the fields stay editable behind the "locked" banner.
  private readonly SMSCTL_CONTROLS = [
    'smsctlEnabled', 'smsctlAllowed', 'smsctlTtl', 'smsctlFailures',
  ];

  ngOnInit(): void {
    this.sub.add(this.ds.observeStatus().subscribe((s) => {
      this.cellState = s.cell?.state || '';
      this.syncSmsCtlGate();
    }));
    this.applyData(this.ds.snapshot());
    this.syncSmsCtlGate();
    this.loading = false;
    for (const k of this.KEYS)
      this.sub.add(this.ds.observe(k).subscribe(() => {
        if (!this.form.dirty) this.applyData(this.ds.snapshot());
      }));
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }

  /// Lock the SMS-control fields unless the operator is an Admin AND the modem
  /// is registered — enabling a channel that physically cannot deliver is a
  /// silent no-op. emitEvent:false so toggling the gate never marks the form
  /// dirty, which would stop live ds updates from re-applying.
  private syncSmsCtlGate(): void {
    const unlocked = this.isAdmin && this.modemReady;
    for (const name of this.SMSCTL_CONTROLS) {
      const c = this.form.get(name);
      if (!c) continue;
      if (unlocked && c.disabled) c.enable({ emitEvent: false });
      else if (!unlocked && c.enabled) c.disable({ emitEvent: false });
    }
  }

  private applyData(d: Record<string, unknown>): void {
    // getRawValue(), not value: a disabled control is omitted from .value, so
    // the ?? fallbacks would read undefined once the gate locks the fields.
    const cur = this.form.getRawValue();
    this.form.patchValue({
      apn:       d['cell.apn']               ?? cur.apn,
      apnCid:    d['cell.apn.cid']           ?? cur.apnCid,
      modemTty:  d['cell.modem.tty']         ?? cur.modemTty,
      gpsTty:    d['cell.gps.tty']           ?? cur.gpsTty,
      pollSec:   d['cell.poll.interval.sec'] ?? cur.pollSec,
      gpsEnable: d['cell.gps.enable']        ?? cur.gpsEnable,
      rat:       d['cell.rat']               ?? cur.rat,
      smsEnable: d['sms.enable']             ?? cur.smsEnable,
      smsctlEnabled:  d['smsctl.enabled']           ?? cur.smsctlEnabled,
      smsctlAllowed:  d['smsctl.allowed.numbers']   ?? cur.smsctlAllowed,
      smsctlTtl:      d['smsctl.session.ttl.sec']   ?? cur.smsctlTtl,
      smsctlFailures: d['smsctl.lockout.failures']  ?? cur.smsctlFailures,
    });
  }

  save(): void {
    if (!this.isAdmin) return;
    this.saving = true;
    // Raw: the SMS-control fields are disabled while the modem is down, and a
    // disabled control is dropped from .value — saving would blank them out.
    const v = this.form.getRawValue();
    this.ds.write([
      { key: 'cell.apn',               value: v.apn ?? '' },
      { key: 'cell.apn.cid',           value: Number(v.apnCid) || 1 },
      { key: 'cell.modem.tty',         value: v.modemTty ?? '' },
      { key: 'cell.gps.tty',           value: v.gpsTty ?? '' },
      { key: 'cell.poll.interval.sec', value: Number(v.pollSec) || 30 },
      { key: 'cell.gps.enable',        value: !!v.gpsEnable },
      { key: 'cell.rat',               value: v.rat ?? '' },
      { key: 'sms.enable',             value: !!v.smsEnable },
      { key: 'smsctl.enabled',           value: !!v.smsctlEnabled },
      { key: 'smsctl.allowed.numbers',   value: v.smsctlAllowed ?? '' },
      { key: 'smsctl.session.ttl.sec',   value: Number(v.smsctlTtl) || 600 },
      { key: 'smsctl.lockout.failures',  value: Number(v.smsctlFailures) || 5 },
    ]).subscribe({
      next: (r) => {
        this.saving = false;
        if (r.ok) { this.toast.success(this.i18n.text('cellcfg.saved')); this.form.markAsPristine(); }
        else this.toast.error(this.i18n.text('common.saveFailed'));
      },
      error: () => { this.saving = false; this.toast.error(this.i18n.text('common.saveFailed')); },
    });
  }
}
