import { Component, Output, EventEmitter } from '@angular/core';

import { environment } from '../../../environments/environment';

@Component({
  selector: 'app-advanced-submenu',
  template: `
    <div class="subnav-bar">
      <a class="subnav-tab" [class.active]="active === 'reboot'"
         (click)="select('reboot')">
        <clr-icon shape="power"></clr-icon>
        <span>{{ 'tab.reboot' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'factory'"
         (click)="select('factory')">
        <clr-icon shape="trash"></clr-icon>
        <span>{{ 'tab.factory' | t }}</span>
      </a>
      <a class="subnav-tab" *ngIf="!hidden('transfer')" [class.active]="active === 'transfer'"
         (click)="select('transfer')">
        <clr-icon shape="two-way-arrows"></clr-icon>
        <span>{{ 'tab.transfer' | t }}</span>
      </a>
    </div>
  `,
  // styles provided by global .subnav-bar / .subnav-tab in styles.scss
})
export class AdvancedSubmenuComponent {
  active = 'reboot';
  hidden(tab: string): boolean { return environment.hiddenTabs.includes(tab); }
  @Output() nav = new EventEmitter<string>();
  select(item: string): void { this.active = item; this.nav.emit(item); }
}
