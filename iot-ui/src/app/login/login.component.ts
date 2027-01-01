import { Component } from '@angular/core';
import { Router } from '@angular/router';
import { HttpsvcService } from '../../common/httpsvc.service';
import { SessionService } from '../../common/session.service';
import { I18nService } from '../../common/i18n/i18n.service';
import { ICONS } from '../../common/icons';

@Component({
  selector: 'app-login',
  templateUrl: './login.component.html',
  styleUrls: ['./login.component.scss']
})
export class LoginComponent {
  readonly logo = ICONS.logo;
  id = 'admin';
  password = '';
  error = '';
  loggingIn = false;

  constructor(
    private http: HttpsvcService,
    private session: SessionService,
    private router: Router,
    private i18n: I18nService
  ) {}

  onLogin(): void {
    if (!this.id || !this.password) {
      this.error = this.i18n.text('login.missing');
      return;
    }
    this.loggingIn = true;
    this.error = '';
    this.http.login({ id: this.id, password: this.password }).subscribe({
      next: (r) => {
        this.loggingIn = false;
        if (r.ok) {
          this.session.setFromLogin(r.access);
          this.router.navigate(['/main']);
        } else {
          this.error = r.err || this.i18n.text('login.failed');
        }
      },
      error: (err) => {
        this.loggingIn = false;
        this.error = err?.error?.err || this.i18n.text('login.unreachable');
      }
    });
  }
}
