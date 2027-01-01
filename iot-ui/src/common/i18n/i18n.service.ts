import { Injectable } from '@angular/core';
import { en, TextKey } from './en';
import { Language, LANGUAGES } from './languages';

/** Where the browser keeps the chosen language. */
const STORAGE_KEY = 'iot.lang';

const byCode = (code: string | null | undefined) =>
  LANGUAGES.find(l => l.code === code);

/** The UI's text in the chosen language. */
@Injectable({ providedIn: 'root' })
export class I18nService {
  language: Language = LANGUAGES[0];
  private dictionary: Record<string, string> = en;

  /** The chooser's entries: the released languages and the one in use. */
  get choices(): Language[] {
    return LANGUAGES.filter(l => l.released || l === this.language);
  }

  /** At startup: ?lang= in the address (stored), else the stored choice, else
   *  the browser's language if it is released, else English. An unknown code
   *  is ignored. */
  init(): Promise<void> {
    const asked = byCode(new URLSearchParams(window.location.search).get('lang'));
    if (asked) return this.choose(asked.code);
    const preferred = byCode(navigator.language?.slice(0, 2));
    return this.use(byCode(this.stored()) ??
                    (preferred?.released ? preferred : LANGUAGES[0]));
  }

  /** Switches language and remembers it. */
  choose(code: string): Promise<void> {
    const language = byCode(code);
    if (!language) return Promise.resolve();
    try { localStorage.setItem(STORAGE_KEY, code); } catch { /* private mode */ }
    return this.use(language);
  }

  /** The text for a key; {name} is replaced from params. */
  text(key: TextKey, params?: Record<string, string | number>): string {
    let value = this.dictionary[key] || en[key];
    for (const [name, with_] of Object.entries(params ?? {})) {
      value = value.replace(`{${name}}`, String(with_));
    }
    return value;
  }

  private stored(): string | null {
    try { return localStorage.getItem(STORAGE_KEY); } catch { return null; }
  }

  // A language whose file cannot be fetched leaves the UI as it was, never
  // blank.
  private use(language: Language): Promise<void> {
    const loaded = language.load ? language.load() : Promise.resolve(en);
    return loaded.then(dictionary => {
      this.dictionary = dictionary;
      this.language = language;
      document.documentElement.lang = language.code;
    }).catch(() => undefined);
  }
}
