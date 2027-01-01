import { Component, Output, EventEmitter } from '@angular/core';

import { environment } from '../../../environments/environment';

@Component({
  selector: 'app-sensors-submenu',
  template: `
    <div class="subnav-bar">
      <a class="subnav-tab" *ngIf="!hidden('env')" [class.active]="active === 'env'"
         (click)="select('env')">
        <clr-icon shape="thermometer"></clr-icon>
        <span>{{ 'tab.sensors' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'gps'"
         (click)="select('gps')">
        <clr-icon shape="map-marker"></clr-icon>
        <span>{{ 'tab.gps' | t }}</span>
      </a>
    </div>
  `,
  // styles provided by global .subnav-bar / .subnav-tab in styles.scss
})
export class SensorsSubmenuComponent {
  active = environment.hiddenTabs.includes('env') ? 'gps' : 'env';
  hidden(tab: string): boolean { return environment.hiddenTabs.includes(tab); }
  @Output() nav = new EventEmitter<string>();
  select(item: string): void { this.active = item; this.nav.emit(item); }
}
