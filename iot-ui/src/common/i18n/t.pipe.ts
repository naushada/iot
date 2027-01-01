import { Pipe, PipeTransform } from '@angular/core';
import { TextKey } from './en';
import { I18nService } from './i18n.service';

/** {{ 'login.signIn' | t }} — impure, so a change of language shows at once. */
@Pipe({ name: 't', pure: false })
export class TPipe implements PipeTransform {
  constructor(private i18n: I18nService) {}

  transform(key: TextKey, params?: Record<string, string | number>): string {
    return this.i18n.text(key, params);
  }
}
