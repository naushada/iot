import { Dictionary } from './en';

export interface Language {
  code: string;
  /** The language's name in its own script. */
  name: string;
  /** Locale for dates; digits stay 0-9. */
  locale: string;
  /** Offered in the chooser. A language that is not can still be previewed
   *  with ?lang=<code>. */
  released: boolean;
  /** Written right to left: the whole page is mirrored. */
  rtl?: boolean;
  /** Fetches the text; absent for English, which is built in. */
  load?: () => Promise<Dictionary>;
}

export const LANGUAGES: Language[] = [
  { code: 'en', name: 'English', locale: 'en-US', released: true },
  { code: 'hi', name: 'हिन्दी', locale: 'hi-IN-u-nu-latn', released: true,
    load: () => import('./hi').then(m => m.dictionary) },
  { code: 'mr', name: 'मराठी', locale: 'mr-IN-u-nu-latn', released: true,
    load: () => import('./mr').then(m => m.dictionary) },
  { code: 'ur', name: 'اردو', locale: 'ur-IN-u-nu-latn', released: true, rtl: true,
    load: () => import('./ur').then(m => m.dictionary) },
];
