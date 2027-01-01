import { Component, Output, EventEmitter } from '@angular/core';

@Component({
  selector: 'app-wan-submenu',
  template: `
    <div class="subnav-bar">
      <a class="subnav-tab" [class.active]="active === 'wifi'"
         (click)="select('wifi')">
        <clr-icon shape="wifi"></clr-icon>
        <span>{{ 'tab.wifiConfig' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'scan'"
         (click)="select('scan')">
        <clr-icon shape="search"></clr-icon>
        <span>{{ 'tab.scan' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'priority'"
         (click)="select('priority')">
        <clr-icon shape="bars"></clr-icon>
        <span>{{ 'tab.priority' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'cellular'"
         (click)="select('cellular')">
        <clr-icon shape="mobile"></clr-icon>
        <span>{{ 'tab.cellConfig' | t }}</span>
      </a>
      <a class="subnav-tab" [class.active]="active === 'cellstatus'"
         (click)="select('cellstatus')">
        <clr-icon shape="eye"></clr-icon>
        <span>{{ 'tab.cellStatus' | t }}</span>
      </a>
    </div>
  `,
  // styles provided by global .subnav-bar / .subnav-tab in styles.scss
})
export class WanSubmenuComponent {
  active = 'wifi';
  @Output() nav = new EventEmitter<string>();
  select(item: string): void { this.active = item; this.nav.emit(item); }
}
