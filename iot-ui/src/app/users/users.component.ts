import { Component, OnDestroy, OnInit } from '@angular/core';
import { Subscription } from 'rxjs';
import { HttpsvcService } from '../../common/httpsvc.service';
import { DataStoreService } from '../../common/datastore.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';
import { UserAccount } from '../../common/app-globals';
import { environment } from '../../environments/environment';

import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-users',
  template: `
    <div class="page">
      <h3>{{ 'nav.users' | t }}</h3>

      <ng-container *ngIf="isAdmin; else noAccess">
        <!-- Create / update -->
        <div class="form-grid" style="align-items:end;">
          <clr-input-container>
            <label>{{ 'login.userId' | t }}</label>
            <input clrInput [(ngModel)]="newId" placeholder="alice" />
          </clr-input-container>
          <clr-password-container>
            <label>{{ 'lan.password' | t }}</label>
            <input clrPassword type="password" [(ngModel)]="newPassword" placeholder="••••••••" />
          </clr-password-container>
          <clr-select-container>
            <label>{{ 'users.access' | t }}</label>
            <select clrSelect [(ngModel)]="newAccess">
              <option *ngFor="let a of accessLevels" [value]="a">{{ a }}</option>
            </select>
          </clr-select-container>
          <div class="btn-cell">
            <button class="btn btn-primary" (click)="create()" [disabled]="saving">
              {{ (saving ? 'common.saving' : 'users.add') | t }}
            </button>
          </div>
        </div>
        <p class="hint">{{ 'users.hint' | t }}
          <span *ngIf="esp32" [innerHTML]="'users.adminEsp' | t"></span>
          <span *ngIf="!esp32" [innerHTML]="'users.adminLinux' | t"></span>
        </p>

        <!-- User list -->
        <p class="hint" *ngIf="failed">
          {{ 'common.noDevice' | t }}
          <button type="button" class="btn btn-sm" (click)="reload()">{{ 'common.retry' | t }}</button>
        </p>
        <clr-datagrid [clrDgLoading]="loading" style="margin-top:20px;">
          <clr-dg-column>{{ 'login.userId' | t }}</clr-dg-column>
          <clr-dg-column>{{ 'users.access' | t }}</clr-dg-column>
          <clr-dg-column>{{ 'common.actions' | t }}</clr-dg-column>

          <clr-dg-row *clrDgItems="let u of users">
            <clr-dg-cell>{{ u.id }}</clr-dg-cell>
            <clr-dg-cell>
              <app-status-badge [label]="u.access" [state]="u.access==='Admin' ? 'connected' : 'idle'"></app-status-badge>
            </clr-dg-cell>
            <clr-dg-cell>
              <button class="btn btn-sm btn-danger" *ngIf="u.id !== 'admin'" (click)="remove(u.id)">{{ 'common.delete' | t }}</button>
              <span *ngIf="u.id === 'admin'" class="hint">{{ 'users.builtin' | t }}</span>
            </clr-dg-cell>
          </clr-dg-row>

          <clr-dg-footer>{{ (users.length === 1 ? 'count.user.one' : 'count.user.many') | t: { n: users.length } }}</clr-dg-footer>
        </clr-datagrid>
      </ng-container>

      <ng-template #noAccess>
        <p class="hint">{{ 'users.noAccess' | t }}</p>
      </ng-template>
    </div>
  `,
  styles: [`
    .page { padding: 24px; }
    h3 { color: #333; margin: 0 0 20px 0; font-size: 16px; font-weight: 600; }
    .hint { color: #888; font-size: 12px; margin-top: 8px; }
    .btn-cell { display: flex; align-items: flex-end; }
    .btn-cell .btn-primary { white-space: nowrap; }
  `]
})
export class UsersComponent implements OnInit, OnDestroy {
  users: UserAccount[] = [];
  newId = '';
  newPassword = '';
  newAccess = 'Viewer';
  // Engineer exists on the ESP32 device only.
  readonly esp32 = environment.device === 'esp32';
  accessLevels = environment.device === 'esp32' ? ['Admin', 'Engineer', 'Viewer'] : ['Admin', 'Viewer'];
  loading = false;
  failed = false;
  saving = false;
  private sub?: Subscription;

  get isAdmin(): boolean { return this.session.isAdmin; }

  constructor(private http: HttpsvcService, private session: SessionService,
              private toast: ToastService, private ds: DataStoreService, private i18n: I18nService) {}

  ngOnInit(): void {
    if (!this.isAdmin) return;
    this.sub = this.ds.users.changes.subscribe((s) => {
      this.users = s.data || [];
      // The spinner is for the first load; later ones keep the list usable.
      this.loading = s.loading && !s.data;
      this.failed = s.failed;
    });
    this.reload();
  }

  ngOnDestroy(): void { this.sub?.unsubscribe(); }

  reload(): void { this.ds.users.refresh(); }

  create(): void {
    if (!this.newId || !this.newPassword) { this.toast.error(this.i18n.text('users.required')); return; }
    this.saving = true;
    this.http.createUser({ id: this.newId, password: this.newPassword, access: this.newAccess }).subscribe({
      next: (r) => {
        this.saving = false;
        if (r.ok) {
          this.toast.success(this.i18n.text('users.saved', { id: r.id ?? '' }));
          this.newId = ''; this.newPassword = ''; this.newAccess = 'Viewer';
          this.reload();
        } else { this.toast.error(r.err || this.i18n.text('users.saveFailed')); }
      },
      error: (e) => { this.saving = false; this.toast.error(e?.error?.err || this.i18n.text('users.saveFailed')); }
    });
  }

  remove(id: string): void {
    this.http.deleteUser(id).subscribe({
      next: (r) => {
        if (r.ok) { this.toast.success(this.i18n.text('users.deleted', { id: id })); this.reload(); }
        else { this.toast.error(r.err || this.i18n.text('users.deleteFailed')); }
      },
      error: (e) => this.toast.error(e?.error?.err || this.i18n.text('users.deleteFailed'))
    });
  }
}
