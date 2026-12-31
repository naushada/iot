import { BehaviorSubject, Observable, Subscription } from 'rxjs';
import { timeout } from 'rxjs/operators';

/// What a page shows: what was last fetched, and how the latest fetch is going.
export interface Cached<T> {
  data?: T;
  loading: boolean;
  failed: boolean;
}

/// One GET whose answer is kept for the session, for data that is neither a
/// data store key nor part of /status (.claude/skills/iot-ui/SKILL.md). A page
/// paints from the cache at once; the device may take many seconds to answer.
export class CachedResource<T> {
  /// Longer than this and the page offers a retry. The same as the cloud relay
  /// waits for a board on a weak link.
  private static readonly PATIENCE_MS = 10 * 60000;

  private readonly state =
    new BehaviorSubject<Cached<T>>({ loading: false, failed: false });
  private request?: Subscription;

  constructor(private readonly fetch: () => Observable<T>) {}

  /// The current state, then every change.
  get changes(): Observable<Cached<T>> { return this.state.asObservable(); }

  /// Fetches only if there is nothing yet and no fetch is under way.
  ensure(): void {
    const { data, loading } = this.state.value;
    if (data === undefined && !loading) this.refresh();
  }

  /// Fetches again; what is cached stays on screen meanwhile.
  refresh(): void {
    this.request?.unsubscribe();
    this.state.next({ data: this.state.value.data, loading: true, failed: false });
    this.request = this.fetch().pipe(timeout(CachedResource.PATIENCE_MS)).subscribe({
      next: (data) => this.state.next({ data, loading: false, failed: false }),
      error: () => this.state.next(
        { data: this.state.value.data, loading: false, failed: true }),
    });
  }

  /// Like `changes`, and fetches now and again `delayMs()` after each answer
  /// for as long as it is subscribed, so requests never pile up.
  poll(delayMs: () => number): Observable<Cached<T>> {
    return new Observable<Cached<T>>((subscriber) => {
      let timer: ReturnType<typeof setTimeout> | undefined;
      const sub = this.state.subscribe((s) => {
        subscriber.next(s);
        if (timer) clearTimeout(timer);
        if (!s.loading) timer = setTimeout(() => this.refresh(), delayMs());
      });
      this.refresh();
      return () => {
        if (timer) clearTimeout(timer);
        sub.unsubscribe();
      };
    });
  }

  /// Forgets everything: another user may sign in next.
  clear(): void {
    this.request?.unsubscribe();
    this.state.next({ loading: false, failed: false });
  }
}
