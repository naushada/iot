import { Component, Output, EventEmitter } from '@angular/core';

import { environment } from '../../../environments/environment';

@Component({
  selector: 'app-routing-submenu',
  template: `
    <div class="subnav-bar">
      <a class="subnav-tab" [class.active]="active === 'routes'"
         (click)="select('routes')">
        <clr-icon shape="world"></clr-icon>
        <span>{{ 'tab.routes' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'ports'"
         (click)="select('ports')">
        <clr-icon shape="network-globe"></clr-icon>
        <span>{{ 'tab.ports' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'dnat'"
         (click)="select('dnat')">
        <clr-icon shape="two-way-arrows"></clr-icon>
        <span>{{ 'tab.dnat' | t }}</span>
      </a>
      <a class="subnav-tab" *ngIf="!hidden('nat')" [class.active]="active === 'nat'"
         (click)="select('nat')">
        <clr-icon shape="switch"></clr-icon>
        <span>{{ 'tab.nat' | t }}</span>
      </a>
      <a class="subnav-tab" *ngIf="!hidden('rules')" [class.active]="active === 'rules'"
         (click)="select('rules')">
        <clr-icon shape="firewall"></clr-icon>
        <span>{{ 'tab.rules' | t }}</span>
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
