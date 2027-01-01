import { Component, Input } from '@angular/core';
import { HttpsvcService } from '../../common/httpsvc.service';
import { SessionService } from '../../common/session.service';

/// Advanced operations: Reboot, Factory Reset, Transfer (placeholder). Each
/// destructive action is Admin-gated + explicitly confirmed. The server arms a
/// /run/iot trigger that a root systemd .path unit performs (iot-httpd itself
/// is unprivileged) — see modules/http-server POST /api/v1/system/*.
import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-advanced',
  template: `
    <div class="page">
      <!-- ── Reboot ───────────────────────────────────────────── -->
      <ng-container *ngIf="panel==='reboot'">
        <h3>{{ 'tab.reboot' | t }}</h3>
        <p class="hint" [innerHTML]="'adv.rebootHint' | t"></p>
        <label class="ck">
          <input type="checkbox" #rc (change)="rebootOk = rc.checked">
          {{ 'adv.understand' | t }}
        </label>
        <div class="act">
          <button class="btn btn-warning" [disabled]="!rebootOk || busy || !isAdmin"
                  (click)="doReboot()">{{ busy ? '…' : ('adv.rebootButton' | t) }}</button>
        </div>
      </ng-container>

      <!-- ── Factory Reset ────────────────────────────────────── -->
      <ng-container *ngIf="panel==='factory'">
        <h3>{{ 'tab.factory' | t }}</h3>
        <p class="warn" [innerHTML]="'adv.factoryWarn' | t"></p>
        <clr-input-container>
          <label>{{ 'adv.typePre' | t }} <code>RESET</code> {{ 'adv.typePost' | t }}</label>
          <input clrInput type="text" #rw (input)="resetWord = rw.value"
                 placeholder="RESET" autocomplete="off" />
        </clr-input-container>
        <div class="act">
          <button class="btn btn-danger" [disabled]="resetWord!=='RESET' || busy || !isAdmin"
                  (click)="doFactoryReset()">{{ busy ? '…' : ('tab.factory' | t) }}</button>
        </div>
      </ng-container>

      <!-- ── Transfer (re-home to a new owner) ─────────────────── -->
      <ng-container *ngIf="panel==='transfer'">
        <h3>{{ 'tab.transfer' | t }}</h3>
        <p class="warn" [innerHTML]="'adv.transferWarn' | t"></p>
        <clr-input-container>
          <label>{{ 'adv.typePre' | t }} <code>TRANSFER</code> {{ 'adv.typePost' | t }}</label>
          <input clrInput type="text" #tw (input)="transferWord = tw.value"
                 placeholder="TRANSFER" autocomplete="off" />
        </clr-input-container>
        <div class="act">
          <button class="btn btn-danger" [disabled]="transferWord!=='TRANSFER' || busy || !isAdmin"
                  (click)="doTransfer()">{{ busy ? '…' : ('adv.transferButton' | t) }}</button>
        </div>
      </ng-container>

      <p *ngIf="!isAdmin" class="warn" [innerHTML]="'adv.needAdmin' | t"></p>
      <p *ngIf="msg" class="msg">{{ msg }}</p>
    </div>
  `,
  styles: [`
    .page { padding: 24px; max-width: 640px; }
    h3 { font-size: 16px; font-weight: 600; color: #333; margin: 0 0 12px 0; }
    .hint { color: #666; font-size: 13px; }
    .warn { color: #b71c1c; font-size: 13px; background: #fdecea; border: 1px solid #f5c6cb;
            border-radius: 4px; padding: 10px 12px; }
    .ck { display: block; margin: 14px 0; font-size: 13px; color: #444; }
    .act { margin-top: 8px; }
    .btn-warning { background: #e08e0b; color: #fff; }
    .btn-danger  { background: #c62828; color: #fff; }
    .btn:disabled { opacity: 0.5; cursor: not-allowed; }
    .msg { margin-top: 14px; font-size: 13px; color: #0072a3; }
  `]
})
export class AdvancedComponent {
  @Input() panel: 'reboot' | 'factory' | 'transfer' = 'reboot';
  rebootOk = false;
  resetWord = '';
  transferWord = '';
  busy = false;
  msg = '';

  constructor(private http: HttpsvcService, private session: SessionService, private i18n: I18nService) {}

  get isAdmin(): boolean { return this.session.canEdit; }

  doReboot(): void {
    this.busy = true; this.msg = '';
    this.http.systemReboot().subscribe({
      next: (r) => {
        this.busy = false;
        this.msg = r.ok ? this.i18n.text('adv.rebooting')
                        : this.i18n.text('common.error', { err: r.err || this.i18n.text('adv.failed') });
      },
      error: () => { this.busy = false; this.msg = this.i18n.text('adv.rebootSent'); }
    });
  }

  doFactoryReset(): void {
    this.busy = true; this.msg = '';
    this.http.systemFactoryReset().subscribe({
      next: (r) => {
        this.busy = false;
        this.msg = r.ok ? this.i18n.text('adv.resetting')
                        : this.i18n.text('common.error', { err: r.err || this.i18n.text('adv.failed') });
      },
      error: () => { this.busy = false; this.msg = this.i18n.text('adv.resetSent'); }
    });
  }

  doTransfer(): void {
    this.busy = true; this.msg = '';
    // Transfer keeps the network up (no reboot), so the HTTP connection stays
    // alive — a transport error here is a real failure, reported honestly
    // (unlike reboot/factory-reset where the drop is expected).
    this.http.systemTransfer().subscribe({
      next: (r) => {
        this.busy = false;
        this.msg = r.ok
          ? this.i18n.text('adv.transferring')
          : this.i18n.text('common.error', { err: r.err || this.i18n.text('adv.failed') });
      },
      error: () => { this.busy = false; this.msg = this.i18n.text('adv.transferFailed'); }
    });
  }
}
