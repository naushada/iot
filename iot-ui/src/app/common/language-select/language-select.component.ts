import { Component } from '@angular/core';
import { I18nService } from '../../../common/i18n/i18n.service';

/** The language chooser. Hidden while there is only one to choose. */
@Component({
  selector: 'app-language-select',
  template: `
    <select class="language" *ngIf="i18n.choices.length > 1"
            [attr.aria-label]="'lang.label' | t"
            [ngModel]="i18n.language.code" (ngModelChange)="i18n.choose($event)">
      <option *ngFor="let l of i18n.choices" [value]="l.code">{{ l.name }}</option>
    </select>
  `,
  styles: [`
    .language { padding: 2px 6px; border: 1px solid #ccc; border-radius: 4px;
                background: transparent; color: inherit; font: inherit; }
    .language option { color: #333; }
  `]
})
export class LanguageSelectComponent {
  constructor(public i18n: I18nService) {}
}
