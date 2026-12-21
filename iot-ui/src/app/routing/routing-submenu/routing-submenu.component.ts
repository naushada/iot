import { Component, Output, EventEmitter } from '@angular/core';

import { environment } from '../../../environments/environment';

@Component({
  selector: 'app-routing-submenu',
  template: `
    <div class="subnav-bar">
      <a class="subnav-tab" [class.active]="active === 'routes'"
         (click)="select('routes')">
        <clr-icon shape="world"></clr-icon>
        <span>Routes</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'ports'"
         (click)="select('ports')">
        <clr-icon shape="network-globe"></clr-icon>
        <span>Port Forward</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'dnat'"
         (click)="select('dnat')">
        <clr-icon shape="two-way-arrows"></clr-icon>
        <span>DNAT Target</span>
      </a>
      <a class="subnav-tab" *ngIf="!hidden('nat')" [class.active]="active === 'nat'"
         (click)="select('nat')">
        <clr-icon shape="switch"></clr-icon>
        <span>NAT</span>
      </a>
      <a class="subnav-tab" *ngIf="!hidden('rules')" [class.active]="active === 'rules'"
         (click)="select('rules')">
        <clr-icon shape="firewall"></clr-icon>
        <span>Firewall Rules</span>
      </a>
    </div>
  `,
  // styles provided by global .subnav-bar / .subnav-tab in styles.scss
})
export class RoutingSubmenuComponent {
  active = 'routes';
  hidden(tab: string): boolean { return environment.hiddenTabs.includes(tab); }
  @Output() nav = new EventEmitter<string>();
  select(item: string): void { this.active = item; this.nav.emit(item); }
}
