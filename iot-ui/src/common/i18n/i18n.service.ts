import { Injectable } from '@angular/core';
import { en, TextKey } from './en';
import { Language, LANGUAGES } from './languages';

/** Where the browser keeps the chosen language. */
const STORAGE_KEY = 'iot.lang';

/** Where the browser keeps the chosen text size. */
const SIZE_KEY = 'iot.textSize';

/** Text sizes in percent, offered for right-to-left languages: Urdu letters
 *  are small at the usual size. */
export const TEXT_SIZES = [100, 115, 130, 150];

const byCode = (code: string | null | undefined) =>
  LANGUAGES.find(l => l.code === code);

/** The UI's text in the chosen language. */
@Injectable({ providedIn: 'root' })
export class I18nService {
  language: Language = LANGUAGES[0];
  private dictionary: Record<string, string> = en;
  /** The chosen size; applies only while the language offers it. */
  textSize = Number(this.stored(SIZE_KEY)) || 100;

  /** The chooser's entries: the released languages and the one in use. */
  get choices(): Language[] {
    return LANGUAGES.filter(l => l.released || l === this.language);
  }

  /** At startup: ?lang= in the address (stored), else the stored choice, else
   *  English. An unknown code is ignored. */
  init(): Promise<void> {
    const asked = byCode(new URLSearchParams(window.location.search).get('lang'));
    if (asked) return this.choose(asked.code);
    return this.use(byCode(this.stored(STORAGE_KEY)) ?? LANGUAGES[0]);
  }

  /** Switches language and remembers it. */
  choose(code: string): Promise<void> {
    const language = byCode(code);
    if (!language) return Promise.resolve();
    try { localStorage.setItem(STORAGE_KEY, code); } catch { /* private mode */ }
    return this.use(language);
  }

  /** Sets the text size and remembers it. */
  resize(percent: number): void {
    this.textSize = percent;
    try { localStorage.setItem(SIZE_KEY, String(percent)); } catch { /* private mode */ }
    this.applySize();
  }

  /** The text for a key; {name} is replaced from params. */
  text(key: TextKey, params?: Record<string, string | number>): string {
    let value = this.dictionary[key] || en[key];
    for (const [name, with_] of Object.entries(params ?? {})) {
      value = value.replace(`{${name}}`, String(with_));
    }
    return value;
  }

  private stored(key: string): string | null {
    try { return localStorage.getItem(key); } catch { return null; }
  }

  // The whole page is zoomed: most font sizes are fixed in pixels.
  private applySize(): void {
    const percent = this.language.rtl && TEXT_SIZES.includes(this.textSize)
        ? this.textSize : 100;
    document.documentElement.style.setProperty('--ui-zoom', String(percent / 100));
  }

  // A language whose file cannot be fetched leaves the UI as it was, never
  // blank.
  private use(language: Language): Promise<void> {
    const loaded = language.load ? language.load() : Promise.resolve(en);
    return loaded.then(dictionary => {
      this.dictionary = dictionary;
      this.language = language;
      document.documentElement.lang = language.code;
      document.documentElement.dir = language.rtl ? 'rtl' : 'ltr';
      this.applySize();
    }).catch(() => undefined);
  }
}
