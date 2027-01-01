import { Component } from '@angular/core';
import { I18nService, TEXT_SIZES } from '../../../common/i18n/i18n.service';

/** The language chooser, hidden while there is only one to choose, and beside
 *  it the text size where the language offers one. */
@Component({
  selector: 'app-language-select',
  template: `
    <select class="language size" *ngIf="i18n.language.rtl"
            [attr.aria-label]="'lang.size' | t" [title]="'lang.size' | t"
            [ngModel]="i18n.textSize" (ngModelChange)="i18n.resize($event)">
      <option *ngFor="let s of sizes" [ngValue]="s">{{ s }}%</option>
    </select>
    <select class="language" *ngIf="i18n.choices.length > 1"
            [attr.aria-label]="'lang.label' | t"
            [ngModel]="i18n.language.code" (ngModelChange)="i18n.choose($event)">
      <option *ngFor="let l of i18n.choices" [value]="l.code">{{ l.name }}</option>
    </select>
  `,
  styles: [`
    .language { padding: 2px 6px; border: 1px solid #ccc; border-radius: 4px;
                background: transparent; color: inherit; font: inherit; }
    :host { display: flex; flex-shrink: 0; }
    .language option { color: #333; }
    .size { margin-inline-end: 8px; }
  `]
})
export class LanguageSelectComponent {
  readonly sizes = TEXT_SIZES;
  constructor(public i18n: I18nService) {}
}
