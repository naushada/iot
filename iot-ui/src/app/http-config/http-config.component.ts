import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { FormBuilder, FormGroup } from '@angular/forms';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';
import { DataStoreService } from '../../common/datastore.service';

import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-http-config',
  template: `
    <div class="page">
      <h3>{{ 'http.title' | t }}</h3>

      <div class="info-card">
        <p [innerHTML]="'http.info' | t"></p>
      </div>

      <form [formGroup]="form" (ngSubmit)="save()" *ngIf="!loading">
        <h4 style="margin-top:24px;">{{ 'http.listen' | t }}</h4>
        <div class="form-grid">
          <clr-input-container>
            <label>IP</label>
            <input clrInput [disabled]="!isAdmin" formControlName="ip"
                   placeholder="0.0.0.0" />
            <clr-control-helper *dsDebug><app-ds-hint key="http.listen.ip"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'vpn.port' | t }}</label>
            <input clrInput [disabled]="!isAdmin" type="number"
                   formControlName="port" min="1" max="65535" />
            <clr-control-helper>{{ 'http.portHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="http.listen.port"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-select-container>
            <label>{{ 'http.scheme' | t }}</label>
            <select clrSelect [disabled]="!isAdmin" formControlName="scheme">
              <option value="http">HTTP</option>
              <option value="https">HTTPS</option>
            </select>
            <clr-control-helper *dsDebug><app-ds-hint key="http.listen.scheme"></app-ds-hint></clr-control-helper>
          </clr-select-container>
          <clr-input-container>
            <label>{{ 'http.workers' | t }}</label>
            <input clrInput [disabled]="!isAdmin" type="number"
                   formControlName="workers" min="0" max="64" />
            <clr-control-helper>{{ 'http.workersHelp' | t }}</clr-control-helper>
            <clr-control-helper *dsDebug><app-ds-hint key="http.workers"></app-ds-hint></clr-control-helper>
          </clr-input-container>
        </div>

        <h4 style="margin-top:32px;">TLS <span class="hint">{{ 'http.tlsHint' | t }}</span></h4>
        <div class="form-grid">
          <clr-input-container>
            <label>{{ 'http.cert' | t }}</label>
            <input clrInput [disabled]="!isAdmin" formControlName="cert"
                   placeholder="/etc/iot/certs/server.crt" />
            <clr-control-helper *dsDebug><app-ds-hint key="http.tls.cert"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'http.key' | t }}</label>
            <input clrInput [disabled]="!isAdmin" formControlName="key"
                   placeholder="/etc/iot/certs/server.key" />
            <clr-control-helper *dsDebug><app-ds-hint key="http.tls.key"></app-ds-hint></clr-control-helper>
          </clr-input-container>
          <clr-input-container>
            <label>{{ 'http.ca' | t }} <span class="hint">{{ 'http.caHint' | t }}</span></label>
            <input clrInput [disabled]="!isAdmin" formControlName="ca"
                   placeholder="/etc/iot/certs/ca.crt" />
            <clr-control-helper *dsDebug><app-ds-hint key="http.tls.ca"></app-ds-hint></clr-control-helper>
          </clr-input-container>
        </div>

        <h4 style="margin-top:32px;">Auth</h4>
        <div class="form-grid">
          <clr-checkbox-container>
            <clr-checkbox-wrapper>
              <input type="checkbox" clrCheckbox [disabled]="!isAdmin"
                     [ngModel]="authEnabled"
                     (ngModelChange)="toggleAuth($event)"
                     [ngModelOptions]="{standalone: true}" />
              <label>{{ 'http.auth' | t }}</label>
            </clr-checkbox-wrapper>
            <clr-control-helper>{{ 'http.authHelp' | t }}</clr-control-helper>
          </clr-checkbox-container>
        </div>

        <h4 style="margin-top:32px;">{{ 'http.shell' | t }} <span class="hint">{{ 'http.shellPage' | t }}</span></h4>
        <div class="warn-card" [innerHTML]="'http.shellWarn' | t"></div>
        <div class="form-grid">
          <clr-checkbox-container>
            <clr-checkbox-wrapper>
              <input type="checkbox" clrCheckbox [disabled]="!isAdmin"
                     [ngModel]="shellEnabled"
                     (ngModelChange)="toggleShell($event)"
                     [ngModelOptions]="{standalone: true}" />
              <label>{{ 'http.enableShell' | t }}</label>
            </clr-checkbox-wrapper>
            <clr-control-helper *dsDebug><app-ds-hint key="http.shell.enabled"></app-ds-hint></clr-control-helper>
          </clr-checkbox-container>
        </div>

        <div style="margin-top:24px;" *ngIf="isAdmin">
          <button type="submit" class="btn btn-primary" [disabled]="saving">
            {{ (saving ? 'common.saving' : 'common.save') | t }}
          </button>
        </div>
      </form>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { color: #333; margin: 0 0 12px 0; font-size: 16px; font-weight: 600; }
    h4 { color: #555; margin: 0 0 12px 0; font-size: 14px; font-weight: 600;
         border-bottom: 1px solid #e0e0e0; padding-bottom: 8px; }
    .hint { color: #888; font-weight: normal; font-size: 11px; }
    .info-card {
      background: #f0f5ff; border: 1px solid #b3d4ff; border-radius: 4px;
      padding: 12px 16px; font-size: 13px; color: #333;
    }
    ::ng-deep .info-card code { background: #d0e4ff; padding: 1px 4px; border-radius: 2px; font-size: 12px; }
    .warn-card {
      background: #fff7e6; border: 1px solid #ffd591; border-radius: 4px;
      padding: 12px 16px; font-size: 13px; color: #663c00; margin-bottom: 12px;
    }
  `]
})
export class HttpConfigComponent implements OnInit, OnDestroy {
  form: FormGroup;
  loading = true;
  saving = false;
  authEnabled = true;
  shellEnabled = false;
  private sub = new Subscription();
  private readonly KEYS = [
    'http.listen.ip', 'http.listen.port', 'http.listen.scheme',
    'http.workers', 'http.tls.cert', 'http.tls.key', 'http.tls.ca',
    'http.auth.enabled', 'http.shell.enabled',
  ];

  get isAdmin(): boolean { return this.session.isAdmin; }

  constructor(
    fb: FormBuilder,
    private session: SessionService,
    private toast: ToastService,
    private ds: DataStoreService, private i18n: I18nService) {
    this.form = fb.group({
      ip:      ['0.0.0.0'],
      port:    [8080],
      scheme:  ['http'],
      workers: [4],   // match the schema default (http.lua). A 0 fallback here
                      // clobbered http.workers to 0 on save whenever ds had no
                      // explicit value (the daemon's effective default is 4).
      cert:    [''],
      key:     [''],
      ca:      [''],
    });
    // Listener (ip/port/scheme) is DEPLOY-controlled: the device container
    // publishes host:8081 -> container:8080 (fixed), but the httpd hot-reloads
    // these from ds and rebinds — editing them in the UI rebinds into a
    // publish mismatch and locks the device UI out. Read-only; never saved.
    ['ip', 'port', 'scheme'].forEach(k => this.form.get(k)?.disable());
  }

  ngOnInit(): void {
    // Paint instantly from the shared prefetched cache (no per-page round-trip),
    // then stay live off the appglobal store; re-apply only while the form is
    // pristine so a late prefetch fills the fields without clobbering edits.
    this.applyData(this.ds.snapshot());
    this.loading = false;
    for (const k of this.KEYS)
      this.sub.add(this.ds.observe(k).subscribe(() => {
        if (!this.form.dirty) this.applyData(this.ds.snapshot());
      }));
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }

  private applyData(d: Record<string, unknown>): void {
    this.form.patchValue({
      ip:      d['http.listen.ip']     ?? this.form.value.ip,
      port:    d['http.listen.port']   ?? this.form.value.port,
      scheme:  d['http.listen.scheme'] ?? this.form.value.scheme,
      workers: d['http.workers']       ?? this.form.value.workers,
      cert:    d['http.tls.cert']      ?? this.form.value.cert,
      key:     d['http.tls.key']       ?? this.form.value.key,
      ca:      d['http.tls.ca']        ?? this.form.value.ca,
    });
    const ae = d['http.auth.enabled'];
    if (typeof ae === 'boolean') this.authEnabled = ae;
    const se = d['http.shell.enabled'];
    if (typeof se === 'boolean') this.shellEnabled = se;
  }

  toggleAuth(v: boolean): void {
    this.ds.write([{ key: 'http.auth.enabled', value: v }]).subscribe({
      next: (r) => {
        if (r.ok) { this.authEnabled = v; this.toast.success(this.i18n.text('http.authState', { state: this.i18n.text(v ? 'http.on' : 'http.off') })); }
        else this.toast.error(r.err || this.i18n.text('http.toggleFailed'));
      },
      error: () => this.toast.error(this.i18n.text('http.toggleFailed'))
    });
  }

  toggleShell(v: boolean): void {
    this.ds.write([{ key: 'http.shell.enabled', value: v }]).subscribe({
      next: (r) => {
        if (r.ok) { this.shellEnabled = v; this.toast.success(this.i18n.text('http.shellState', { state: this.i18n.text(v ? 'http.on' : 'http.off') })); }
        else this.toast.error(r.err || this.i18n.text('http.toggleFailed'));
      },
      error: () => this.toast.error(this.i18n.text('http.toggleFailed'))
    });
  }

  save(): void {
    this.saving = true;
    const v = this.form.value;
    // Listener (ip/port/scheme) is deploy-controlled + read-only here, so it
    // is intentionally NOT written — only the safe runtime keys are saved.
    this.ds.write([
      { key: 'http.workers',       value: v.workers },
      { key: 'http.tls.cert',      value: v.cert },
      { key: 'http.tls.key',       value: v.key },
      { key: 'http.tls.ca',        value: v.ca },
    ]).subscribe({
      next: (r) => {
        this.saving = false;
        if (r.ok) this.toast.success(this.i18n.text('http.saved'));
        else this.toast.error(r.err || this.i18n.text('common.saveFailed'));
      },
      error: () => { this.saving = false; this.toast.error(this.i18n.text('common.saveFailed')); }
    });
  }
}
