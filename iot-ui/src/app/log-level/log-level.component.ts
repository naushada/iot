import { Component, OnInit, OnDestroy } from '@angular/core';
import { Subscription } from 'rxjs';
import { DataStoreService } from '../../common/datastore.service';

import { I18nService } from '../../common/i18n/i18n.service';

@Component({
  selector: 'app-log-level',
  template: `
    <div class="log-level">
      <label>{{ 'log.level' | t }}</label>
      <select class="clr-select" [(ngModel)]="level" (change)="save()">
        <option *ngFor="let l of levels" [value]="l">{{ l }}</option>
      </select>
      <span *ngIf="msg" [style.color]="ok?'#66bb6a':'#c62828'"
            style="margin-inline-start:10px;font-size:12px;">{{ msg }}</span>
    </div>
  `,
  styles: [`
    .log-level { display: flex; align-items: center; gap: 10px; padding: 6px 1rem; }
    label { font-size: 12px; color: #9e9e9e; }
    
    .clr-select:focus { outline: none; border-color: #2e7d32; }
  `]
})
export class LogLevelComponent implements OnInit, OnDestroy {
  level = 'INFO';
  levels = ['DEBUG', 'INFO', 'WARNING', 'ERROR'];
  msg = '';
  ok = false;
  private sub = new Subscription();

  constructor(private ds: DataStoreService, private i18n: I18nService) {}

  ngOnInit(): void {
    // Paint from the shared prefetched cache, then stay live off the appglobal
    // store. log.level is written here and re-seeded into the cache on save.
    this.applyLevel(this.ds.getString('log.level', 'INFO'));
    this.sub.add(this.ds.observe('log.level')
      .subscribe(v => this.applyLevel(typeof v === 'string' ? v : 'INFO')));
  }

  ngOnDestroy(): void { this.sub.unsubscribe(); }

  private applyLevel(v: string): void {
    const up = (v || 'INFO').toUpperCase();
    if (this.levels.includes(up)) this.level = up;
  }

  save(): void {
    this.msg = '';
    this.ds.write([{ key: 'log.level', value: this.level }]).subscribe({
      next: (r) => {
        this.ok = r.ok;
        this.msg = r.ok ? this.i18n.text('log.setTo', { level: this.level })
          : this.i18n.text('common.error', { err: r.err ?? '' });
      },
      error: () => { this.ok = false; this.msg = this.i18n.text('common.saveFailed'); }
    });
  }
}
