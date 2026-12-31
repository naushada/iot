import { Component, OnDestroy, OnInit } from '@angular/core';
import { Subscription } from 'rxjs';
import { HttpsvcService } from '../../common/httpsvc.service';
import { DataStoreService } from '../../common/datastore.service';
import { SessionService } from '../../common/session.service';
import { ToastService } from '../../common/toast.service';
import { UserAccount } from '../../common/app-globals';
import { environment } from '../../environments/environment';

@Component({
  selector: 'app-users',
  template: `
    <div class="page">
      <h3>Users</h3>

      <ng-container *ngIf="isAdmin; else noAccess">
        <!-- Create / update -->
        <div class="form-grid" style="align-items:end;">
          <clr-input-container>
            <label>User ID</label>
            <input clrInput [(ngModel)]="newId" placeholder="alice" />
          </clr-input-container>
          <clr-password-container>
            <label>Password</label>
            <input clrPassword type="password" [(ngModel)]="newPassword" placeholder="••••••••" />
          </clr-password-container>
          <clr-select-container>
            <label>Access</label>
            <select clrSelect [(ngModel)]="newAccess">
              <option *ngFor="let a of accessLevels" [value]="a">{{ a }}</option>
            </select>
          </clr-select-container>
          <div class="btn-cell">
            <button class="btn btn-primary" (click)="create()" [disabled]="saving">
              {{ saving ? 'Saving…' : 'Add / Update' }}
            </button>
          </div>
        </div>
        <p class="hint">Existing ID updates that user's password &amp; access.
          <span *ngIf="esp32">Enter <code>admin</code> to change the built-in admin's password.</span>
          <span *ngIf="!esp32">The built-in <code>admin</code> can't be created or deleted here.</span>
        </p>

        <!-- User list -->
        <p class="hint" *ngIf="failed">
          The device did not answer.
          <button type="button" class="btn btn-sm" (click)="reload()">Retry</button>
        </p>
        <clr-datagrid [clrDgLoading]="loading" style="margin-top:20px;">
          <clr-dg-column>User ID</clr-dg-column>
          <clr-dg-column>Access</clr-dg-column>
          <clr-dg-column>Actions</clr-dg-column>

          <clr-dg-row *clrDgItems="let u of users">
            <clr-dg-cell>{{ u.id }}</clr-dg-cell>
            <clr-dg-cell>
              <app-status-badge [label]="u.access" [state]="u.access==='Admin' ? 'connected' : 'idle'"></app-status-badge>
            </clr-dg-cell>
            <clr-dg-cell>
              <button class="btn btn-sm btn-danger" *ngIf="u.id !== 'admin'" (click)="remove(u.id)">Delete</button>
              <span *ngIf="u.id === 'admin'" class="hint">built-in</span>
            </clr-dg-cell>
          </clr-dg-row>

          <clr-dg-footer>{{ users.length }} user{{ users.length===1?'':'s' }}</clr-dg-footer>
        </clr-datagrid>
      </ng-container>

      <ng-template #noAccess>
        <p class="hint">You need Admin access to manage users.</p>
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
              private toast: ToastService, private ds: DataStoreService) {}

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
    if (!this.newId || !this.newPassword) { this.toast.error('ID and password required'); return; }
    this.saving = true;
    this.http.createUser({ id: this.newId, password: this.newPassword, access: this.newAccess }).subscribe({
      next: (r) => {
        this.saving = false;
        if (r.ok) {
          this.toast.success('User ' + r.id + ' saved');
          this.newId = ''; this.newPassword = ''; this.newAccess = 'Viewer';
          this.reload();
        } else { this.toast.error(r.err || 'Failed to save user'); }
      },
      error: (e) => { this.saving = false; this.toast.error(e?.error?.err || 'Failed to save user'); }
    });
  }

  remove(id: string): void {
    this.http.deleteUser(id).subscribe({
      next: (r) => {
        if (r.ok) { this.toast.success('User ' + id + ' deleted'); this.reload(); }
        else { this.toast.error(r.err || 'Delete failed'); }
      },
      error: (e) => this.toast.error(e?.error?.err || 'Delete failed')
    });
  }
}
