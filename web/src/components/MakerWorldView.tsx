import { appUrl } from '../app-url';
import { useEffect, useRef, useState, type FormEvent } from 'react';
import { importFiles } from '../actions';
import { Modal, ModalBody, ModalFooter, ModalTitle } from './Modal';
import { Glyph } from './Glyph';
import './makerworld.css';
import { MAKERWORLD_HISTORY_KEY, makerWorldHistoryState, makerWorldModelId, setMakerWorldDetailOpen } from '../flow/makerworld-history';

interface Creator { name?: string; handle?: string; avatar?: string; certificated?: boolean }
interface SearchHit {
  id: number; title?: string; slug?: string; cover?: string; coverPortrait?: string;
  likeCount?: number; downloadCount?: number; printCount?: number; collectionCount?: number;
  designCreator?: Creator; tags?: string[]; license?: string; isStaffPicked?: boolean; isExclusive?: boolean; designType?: number;
}
interface SearchResponse { total: number; hits: SearchHit[] | null }
interface ForYouResponse { hits: SearchHit[]; seed?: number | string; surplus?: number; refreshId?: string; nextOffset?: number }
interface InstanceHit {
  id: number; profileId?: number; title?: string; cover?: string; score?: number; isDefault?: boolean;
  pictures?: { url?: string; name?: string }[];
  creator?: Creator; instanceCreator?: Creator; downloadCount?: number; printCount?: number;
  ratingCount?: number; ratingScoreTotal?: number; weight?: number; prediction?: number;
  needAms?: boolean; materialCnt?: number; materialColorCnt?: number; publishTime?: string;
  extention?: { modelInfo?: {
    plates?: { index?: number; name?: string; prediction?: number; weight?: number }[];
    compatibility?: { devModelName?: string; devProductName?: string; nozzleDiameter?: number };
    otherCompatibility?: { devProductName?: string; nozzleDiameter?: number }[];
  } };
}
interface RawModelFile {
  modelName?: string; modelFileName?: string; modelType?: string; modelSize?: number;
  unikey?: string; protected?: boolean; isDir?: boolean; dirName?: string; children?: RawModelFile[];
}
interface Design {
  id: number; title?: string; modelId?: string; coverUrl?: string; summary?: string;
  designExtension?: { model_files?: RawModelFile[]; design_video?: { url?: string; name?: string }[] };
  likeCount?: number; downloadCount?: number; printCount?: number; collectionCount?: number; commentCount?: number;
  designCreator?: Creator; license?: string; tags?: string[]; defaultInstanceId?: number;
  createTime?: string; updateTime?: string; isStaffPicked?: boolean; isExclusive?: boolean; designType?: number;
  instances?: InstanceHit[];
}
interface DesignResponse { design: Design; instances: InstanceHit[]; totalInstances?: number }
interface Status { authenticated: boolean; account?: string; name?: string; handle?: string; avatar?: string; uid?: number }

type LoginStep = 'credentials' | 'email' | 'totp';
interface LoginResponse { status?: 'ok' | 'verify_email' | 'verify_totp'; tfaKey?: string; message?: string; authenticated?: boolean; account?: string; name?: string; handle?: string; avatar?: string; uid?: number }

const PAGE_SIZE = 24;

function compact(value: number | undefined): string {
  const n = Number(value) || 0;
  if (n >= 1e6) return `${(n / 1e6).toFixed(n >= 1e7 ? 0 : 1).replace(/\.0$/, '')}M`;
  if (n >= 1e3) return `${(n / 1e3).toFixed(n >= 1e4 ? 0 : 1).replace(/\.0$/, '')}k`;
  return String(n);
}
function plainText(html?: string): string {
  return (html ?? '')
    .replace(/<br\s*\/?>/gi, '\n').replace(/<\/(?:p|div|li|h\d)>/gi, '\n').replace(/<[^>]*>/g, '')
    .replace(/&nbsp;/g, ' ').replace(/&amp;/g, '&').replace(/&lt;/g, '<').replace(/&gt;/g, '>')
    .replace(/&quot;/g, '"').replace(/&#39;/g, "'").replace(/&#(\d+);/g, (_, n) => String.fromCharCode(Number(n)))
    .replace(/\n{3,}/g, '\n\n').trim();
}
function bytesText(value: number | undefined): string {
  const n = Number(value) || 0;
  if (!n) return '';
  if (n >= 1 << 20) return `${(n / (1 << 20)).toFixed(n >= 10 << 20 ? 0 : 1).replace(/\.0$/, '')} MB`;
  if (n >= 1 << 10) return `${Math.round(n / (1 << 10))} KB`;
  return `${n} B`;
}
function rawFilesOf(design?: Design): RawModelFile[] {
  const out: RawModelFile[] = [];
  const walk = (list: RawModelFile[] | undefined, parentDir = '') => {
    for (const file of list ?? []) {
      if (file.isDir) { walk(file.children, file.dirName || file.modelName || parentDir); continue; }
      if (file.unikey && !file.protected) out.push({ ...file, dirName: file.dirName || parentDir });
    }
  };
  walk(design?.designExtension?.model_files);
  return out;
}
function profilesOf(detail: DesignResponse): InstanceHit[] {
  const hits = detail.instances ?? [];
  const rich = detail.design.instances ?? [];
  if (!rich.length) return hits;
  const richById = new Map(rich.map((item) => [item.id, item]));
  const merged = hits.map((hit) => ({ ...hit, ...(richById.get(hit.id) ?? {}) }));
  const seen = new Set(merged.map((item) => item.id));
  for (const item of rich) if (!seen.has(item.id)) merged.push(item);
  return merged;
}
function durationText(seconds: number | undefined): string {
  const total = Math.max(0, Math.round(Number(seconds) || 0));
  if (!total) return '';
  let hours = Math.floor(total / 3600), minutes = Math.round((total % 3600) / 60);
  if (minutes === 60) { hours += 1; minutes = 0; }
  if (hours && minutes) return `${hours}h ${minutes}m`;
  if (hours) return `${hours}h`;
  return `${Math.max(1, minutes)} min`;
}
function ClockIcon() {
  return <svg className="mw-icon" width="13" height="13" viewBox="0 0 16 16" aria-hidden="true"><circle cx="8" cy="8" r="5.5" fill="none" stroke="currentColor" strokeWidth="1.3"/><path d="M8 4.8V8l2.1 1.4" fill="none" stroke="currentColor" strokeWidth="1.3" strokeLinecap="round" strokeLinejoin="round"/></svg>;
}
function PlatesIcon() {
  return <svg className="mw-icon" width="13" height="13" viewBox="0 0 16 16" aria-hidden="true"><path d="M8 2.2 13 4.8 8 7.4 3 4.8zM3 8l5 2.6L13 8M3 11.2l5 2.6 5-2.6" fill="none" stroke="currentColor" strokeWidth="1.3" strokeLinecap="round" strokeLinejoin="round"/></svg>;
}
function PlayIcon() {
  return <svg className="mw-icon" width="13" height="13" viewBox="0 0 16 16" aria-hidden="true"><path d="M5.2 3.4v9.2L12.4 8z" fill="none" stroke="currentColor" strokeWidth="1.3" strokeLinejoin="round"/></svg>;
}
function StarIcon() {
  return <svg className="mw-icon" width="13" height="13" viewBox="0 0 16 16" aria-hidden="true"><path d="M8 2.2 9.75 5.7l3.85.56-2.8 2.72.66 3.82L8 11l-3.46 1.8.66-3.82-2.8-2.72 3.85-.56z" fill="currentColor" stroke="currentColor" strokeWidth="0.7" strokeLinejoin="round"/></svg>;
}
async function errorMessage(response: Response): Promise<string> {
  const text = await response.text();
  try {
    const data = JSON.parse(text) as { error?: string; message?: string };
    if (data.error) return data.error;
    if (data.message) return data.message;
  } catch { /* not JSON */ }
  return text.trim() || `Request failed (${response.status})`;
}

function DownloadIcon() {
  return <svg className="mw-icon" width="13" height="13" viewBox="0 0 16 16" aria-hidden="true"><path d="M8 2.5v7.5M5 7.25 8 10.25l3-3M3 13h10" fill="none" stroke="currentColor" strokeWidth="1.3" strokeLinecap="round" strokeLinejoin="round"/></svg>;
}
function LikeIcon() {
  return <svg className="mw-icon" width="13" height="13" viewBox="0 0 16 16" aria-hidden="true"><path d="M8 13.2S2.8 9.8 2.8 6.1A2.8 2.8 0 0 1 8 4.4a2.8 2.8 0 0 1 5.2 1.7C13.2 9.8 8 13.2 8 13.2z" fill="none" stroke="currentColor" strokeWidth="1.3" strokeLinejoin="round"/></svg>;
}

function Avatar({ src, name, size = 22 }: { src?: string; name?: string; size?: number }) {
  const [broken, setBroken] = useState(false);
  if (src && !broken) return <img className="mw-avatar" src={src} width={size} height={size} alt="" loading="lazy" onError={() => setBroken(true)} />;
  return <span className="mw-avatar mw-avatar-fallback" style={{ width: size, height: size, fontSize: Math.max(9, Math.round(size * 0.42)) }}>{(name ?? '?').slice(0, 1).toUpperCase()}</span>;
}

function LoginDialog({ onClose, onSignedIn }: { onClose(): void; onSignedIn(status: Status): void }) {
  const [step, setStep] = useState<LoginStep>('credentials');
  const [account, setAccount] = useState('');
  const [password, setPassword] = useState('');
  const [code, setCode] = useState('');
  const [tfaKey, setTfaKey] = useState('');
  const [message, setMessage] = useState('');
  const [error, setError] = useState('');
  const [busy, setBusy] = useState(false);

  async function submit(event?: FormEvent) {
    event?.preventDefault();
    if (busy) return;
    setBusy(true); setError('');
    try {
      const payload: Record<string, string> = { account: account.trim() };
      if (step === 'credentials') payload.password = password;
      else {
        payload.code = code.trim();
        if (step === 'totp') payload.tfaKey = tfaKey;
      }
      const response = await fetch(appUrl('/api/makerworld/login'), {
        method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(payload),
      });
      if (!response.ok) throw new Error(await errorMessage(response));
      const result = await response.json() as LoginResponse;
      if (result.status === 'verify_email') {
        setStep('email'); setMessage(result.message ?? 'Enter the verification code sent to your email.'); setCode(''); setPassword('');
        return;
      }
      if (result.status === 'verify_totp') {
        setStep('totp'); setMessage(result.message ?? 'Enter the code from your authenticator app.'); setCode(''); setPassword(''); setTfaKey(result.tfaKey ?? '');
        return;
      }
      onSignedIn({ authenticated: true, account: result.account, name: result.name, handle: result.handle, avatar: result.avatar, uid: result.uid });
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      setBusy(false);
    }
  }

  const title = step === 'credentials' ? 'Sign in to Bambu Lab' : step === 'email' ? 'Check your email' : 'Authenticator code';
  return <Modal size="s" label={title} onClose={onClose}>
    <form onSubmit={(e) => void submit(e)}>
      <ModalTitle title={title} onClose={onClose} />
      <ModalBody>
        {step === 'credentials' ? <>
          <p>Use the same Bambu Lab account you use with MakerWorld. PancakeSlicer stores the sign-in token on this server so it can download models for you.</p>
          <label className="mw-field"><span>Email</span><input className="text" type="email" autoComplete="username" required autoFocus value={account} onChange={(e) => setAccount(e.target.value)} /></label>
          <label className="mw-field"><span>Password</span><input className="text" type="password" autoComplete="current-password" required value={password} onChange={(e) => setPassword(e.target.value)} /></label>
        </> : <>
          <p>{message}</p>
          <label className="mw-field"><span>{step === 'email' ? 'Email code' : 'Authenticator code'}</span>
            <input className="text" inputMode="numeric" autoComplete="one-time-code" required autoFocus value={code} onChange={(e) => setCode(e.target.value)} />
          </label>
        </>}
        {error && <p className="modal-error" role="alert">{error}</p>}
      </ModalBody>
      <ModalFooter>
        {step === 'credentials'
          ? <button type="button" className="btn-ghost" onClick={onClose}>Cancel</button>
          : <button type="button" className="btn-ghost" disabled={busy} onClick={() => { setStep('credentials'); setError(''); setCode(''); setMessage(''); }}>Back</button>}
        <button type="submit" className="btn-primary" disabled={busy}>{busy ? 'Signing in…' : step === 'credentials' ? 'Sign in' : 'Verify'}</button>
      </ModalFooter>
    </form>
  </Modal>;
}

export default function MakerWorldView({ hidden = false }: { hidden?: boolean }) {
  const contentRef = useRef<HTMLDivElement>(null);
  const [status, setStatus] = useState<Status>({ authenticated: false });
  const [loginOpen, setLoginOpen] = useState(false);
  const [query, setQuery] = useState('');
  const [committed, setCommitted] = useState('');
  const [feed, setFeed] = useState<'foryou' | 'search'>('foryou');
  const [hits, setHits] = useState<SearchHit[]>([]);
  const [total, setTotal] = useState(0);
  const [loading, setLoading] = useState(false);
  const [loadingMore, setLoadingMore] = useState(false);
  const [forYouSeed, setForYouSeed] = useState<number | string>(0);
  const [forYouOffset, setForYouOffset] = useState(0);
  const [forYouHasMore, setForYouHasMore] = useState(false);
  const [error, setError] = useState('');
  const [selectedId, setSelectedId] = useState<number | null>(null);
  const [detail, setDetail] = useState<DesignResponse | null>(null);
  const [detailLoading, setDetailLoading] = useState(false);
  const [detailError, setDetailError] = useState('');
  const [profileId, setProfileId] = useState<number | null>(null);
  const [galleryIndex, setGalleryIndex] = useState(0);
  const [downloading, setDownloading] = useState(false);
  const [rawBusy, setRawBusy] = useState<string | null>(null);
  const [downloadError, setDownloadError] = useState('');
  const searchRequest = useRef(0);
  const moreInFlight = useRef(false);
  const sentinelRef = useRef<HTMLDivElement>(null);
  const selectedIdRef = useRef<number | null>(null);
  selectedIdRef.current = selectedId;

  async function loadStatus() {
    try {
      const response = await fetch(appUrl('/api/makerworld/status'));
      if (!response.ok) throw new Error(await errorMessage(response));
      setStatus(await response.json() as Status);
    } catch { /* keep signed-out state */ }
  }

  async function loadForYou(force = false) {
    const ticket = ++searchRequest.current;
    moreInFlight.current = false;
    setLoading(true); setLoadingMore(false); setError('');
    try {
      const response = await fetch(appUrl(`/api/makerworld/for-you${force ? '?refresh=1' : ''}`));
      if (!response.ok) throw new Error(await errorMessage(response));
      const data = await response.json() as ForYouResponse;
      if (ticket !== searchRequest.current) return;
      const next = Array.isArray(data.hits) ? data.hits : [];
      const surplus = Number(data.surplus) || 0;
      setFeed('foryou');
      setCommitted('');
      setHits(next);
      setForYouSeed(data.seed ?? 0);
      setForYouOffset(data.nextOffset ?? next.length);
      setForYouHasMore(surplus > 0 && next.length > 0);
      setTotal(next.length + surplus);
    } catch (failure) {
      if (ticket === searchRequest.current) setError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      if (ticket === searchRequest.current) setLoading(false);
    }
  }

  async function loadMoreForYou() {
    if (loading || loadingMore || moreInFlight.current || !forYouHasMore || feed !== 'foryou') return;
    moreInFlight.current = true;
    const ticket = searchRequest.current;
    const offset = forYouOffset, seed = forYouSeed;
    setLoadingMore(true); setError('');
    try {
      const params = new URLSearchParams({ offset: String(offset), seed: String(seed) });
      const response = await fetch(appUrl(`/api/makerworld/for-you?${params}`));
      if (!response.ok) throw new Error(await errorMessage(response));
      const data = await response.json() as ForYouResponse;
      if (ticket !== searchRequest.current) return;
      const incoming = Array.isArray(data.hits) ? data.hits : [];
      const nextSeed = data.seed ?? seed;
      const surplus = Number(data.surplus) || 0;
      const nextOffset = data.nextOffset ?? (offset + incoming.length);
      setHits((current) => {
        const seen = new Set(current.map((hit) => hit.id));
        const merged = [...current, ...incoming.filter((hit) => !seen.has(hit.id))];
        setTotal(merged.length + surplus);
        return merged;
      });
      setForYouSeed(nextSeed);
      setForYouOffset(nextOffset);
      setForYouHasMore(surplus > 0 && incoming.length > 0 && nextOffset > offset);
    } catch (failure) {
      if (ticket === searchRequest.current) setError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      if (ticket === searchRequest.current) setLoadingMore(false);
      moreInFlight.current = false;
    }
  }

  async function search(keyword: string, offset: number, append: boolean) {
    const ticket = ++searchRequest.current;
    moreInFlight.current = false;
    if (append) setLoadingMore(true); else { setLoading(true); setError(''); }
    try {
      const params = new URLSearchParams({ keyword, limit: String(PAGE_SIZE), offset: String(offset) });
      const response = await fetch(appUrl(`/api/makerworld/search?${params}`));
      if (!response.ok) throw new Error(await errorMessage(response));
      const data = await response.json() as SearchResponse;
      if (ticket !== searchRequest.current) return;
      const next = data.hits ?? [];
      setTotal(data.total ?? 0);
      setHits((current) => append ? [...current, ...next] : next);
    } catch (failure) {
      if (ticket === searchRequest.current) setError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      if (ticket === searchRequest.current) { setLoading(false); setLoadingMore(false); }
    }
  }

  useEffect(() => {
    const state = makerWorldHistoryState(history.state);
    if (state[MAKERWORLD_HISTORY_KEY] != null) {
      const next = { ...state };
      delete next[MAKERWORLD_HISTORY_KEY];
      history.replaceState(Object.keys(next).length ? next : null, '');
    }
    setMakerWorldDetailOpen(false);
    void loadStatus();
    void loadForYou(true);
  }, []);

  useEffect(() => {
    setMakerWorldDetailOpen(selectedId != null);
    return () => setMakerWorldDetailOpen(false);
  }, [selectedId]);

  function submitSearch(event: FormEvent) {
    event.preventDefault();
    const keyword = query.trim();
    setSelectedId(null);
    setDetail(null);
    setDetailError('');
    setDownloadError('');
    if (!keyword) { void loadForYou(true); return; }
    setFeed('search');
    setCommitted(keyword);
    void search(keyword, 0, false);
  }

  async function loadDesign(id: number) {
    setSelectedId(id); setDetail(null); setDetailLoading(true); setDetailError(''); setDownloadError('');
    setProfileId(null); setGalleryIndex(0);
    if (contentRef.current) contentRef.current.scrollTop = 0;
    try {
      const response = await fetch(appUrl(`/api/makerworld/design/${id}`));
      if (!response.ok) throw new Error(await errorMessage(response));
      const data = await response.json() as DesignResponse;
      setDetail(data);
      const instances = profilesOf(data);
      const preferred = instances.find((i) => i.id === data.design?.defaultInstanceId) ?? instances.find((i) => i.isDefault) ?? instances[0];
      setProfileId(preferred?.id ?? null);
    } catch (failure) {
      setDetailError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      setDetailLoading(false);
    }
  }

  async function openDesign(id: number) {
    const state = makerWorldHistoryState(history.state);
    if (state[MAKERWORLD_HISTORY_KEY] !== id) history.pushState({ ...state, [MAKERWORLD_HISTORY_KEY]: id }, '');
    await loadDesign(id);
  }

  function closeDetail() {
    setSelectedId(null); setDetail(null); setDetailError(''); setDownloadError('');
    if (contentRef.current) contentRef.current.scrollTop = 0;
  }

  function backToResults() {
    if (makerWorldModelId(history.state) != null) { history.back(); return; }
    closeDetail();
  }

  useEffect(() => {
    const onPopState = () => {
      const id = makerWorldModelId(history.state);
      if (id != null) {
        if (selectedIdRef.current !== id) void loadDesign(id);
      } else if (selectedIdRef.current != null) {
        closeDetail();
      }
    };
    window.addEventListener('popstate', onPopState);
    return () => window.removeEventListener('popstate', onPopState);
  }, []);

  useEffect(() => {
    if (feed !== 'foryou' || selectedId != null || !forYouHasMore || loadingMore || loading) return;
    const root = contentRef.current, target = sentinelRef.current;
    if (!root || !target || typeof IntersectionObserver === 'undefined') return;
    const observer = new IntersectionObserver((entries) => {
      if (entries.some((entry) => entry.isIntersecting)) void loadMoreForYou();
    }, { root, rootMargin: '600px 0px' });
    observer.observe(target);
    return () => observer.disconnect();
  }, [feed, selectedId, forYouHasMore, loadingMore, loading, hits.length, forYouOffset, forYouSeed]);

  function requestModel(raw: boolean, params: URLSearchParams) {
    return fetch(appUrl(`${raw ? '/api/makerworld/raw' : '/api/makerworld/download'}?${params}`));
  }
  function filenameFrom(response: Response, fallback: string): string {
    const disposition = response.headers.get('Content-Disposition') ?? '';
    const match = /filename="?([^";]+)"?/i.exec(disposition);
    return match?.[1] || fallback;
  }
  async function fetchRawFile(file: RawModelFile): Promise<File> {
    const params = new URLSearchParams({
      design: String(detail!.design.id), key: file.unikey ?? '', modelType: file.modelType ?? '',
      modelName: file.modelName ?? '', modelFileName: file.modelFileName ?? '', dirName: file.dirName ?? '',
    });
    const response = await requestModel(true, params);
    if (response.status === 401) { setStatus({ authenticated: false }); setLoginOpen(true); }
    if (!response.ok) throw new Error(await errorMessage(response));
    const fallback = file.modelName || file.modelFileName || `makerworld-${detail!.design.id}.${file.modelType || 'bin'}`;
    const name = filenameFrom(response, fallback);
    const blob = await response.blob();
    if (!blob.size) throw new Error(`MakerWorld returned an empty file for ${name}.`);
    return new File([blob], name, { type: 'application/octet-stream' });
  }
  async function openRawFile(file: RawModelFile) {
    if (!detail || rawBusy) return;
    if (!status.authenticated) {
      setDownloadError('Sign in with your Bambu Lab account to download this model file.');
      setLoginOpen(true);
      return;
    }
    setRawBusy(file.unikey ?? file.modelName ?? 'file'); setDownloadError('');
    try {
      const model = await fetchRawFile(file);
      const supported = /\.(stl|obj|3mf|step|stp|drc)$/i.test(model.name);
      if (!supported) throw new Error(`${model.name} isn't a format Prepare can open directly (supported: STL, OBJ, 3MF, STEP).`);
      const count = await importFiles([model], { sourceUrl: `https://makerworld.com/en/models/${detail.design.id}` });
      if (!count) throw new Error("We couldn't open that model file in Prepare.");
    } catch (failure) {
      setDownloadError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      setRawBusy(null);
    }
  }
  async function downloadAndOpen() {
    if (!detail || profileId == null || downloading) return;
    if (!status.authenticated) {
      setDownloadError('Sign in with your Bambu Lab account to download this model.');
      setLoginOpen(true);
      return;
    }
    setDownloading(true); setDownloadError('');
    const selected = profilesOf(detail).find((i) => i.id === profileId);
    const params = new URLSearchParams({ design: String(detail.design.id), instance: String(profileId) });
    if (selected?.profileId) params.set('profile', String(selected.profileId));
    if (detail.design.modelId) params.set('model', detail.design.modelId);
    try {
      const response = await requestModel(false, params);
      if (response.status === 401) {
        setStatus({ authenticated: false });
        setLoginOpen(true);
      }
      if (!response.ok) {
        const message = await errorMessage(response);
        const fallbackFiles = rawFilesOf(detail.design).filter((f) => /\.(stl|obj|3mf|step|stp|drc)$/i.test(f.modelName || f.modelFileName || ''));
        if ((response.status === 403 || response.status === 404) && fallbackFiles.length > 0) {
          const files: File[] = [];
          for (const raw of fallbackFiles) files.push(await fetchRawFile(raw));
          if (files.length) {
            const count = await importFiles(files, { sourceUrl: `https://makerworld.com/en/models/${detail.design.id}` });
            if (count) return;
          }
        }
        throw new Error(message);
      }
      const safeTitle = (detail.design.title ?? `makerworld-${detail.design.id}`).replace(/[\\/:*?"<>|]+/g, '').trim().slice(0, 100) || `makerworld-${detail.design.id}`;
      const name = filenameFrom(response, `${safeTitle}.3mf`);
      const blob = await response.blob();
      if (!blob.size) throw new Error('MakerWorld returned an empty print file.');
      const file = new File([blob], name.endsWith('.3mf') ? name : `${name}.3mf`, { type: 'model/3mf' });
      const count = await importFiles([file], { sourceUrl: `https://makerworld.com/en/models/${detail.design.id}` });
      if (!count) throw new Error("We couldn't open that model in Prepare.");
    } catch (failure) {
      setDownloadError(failure instanceof Error ? failure.message : String(failure));
    } finally {
      setDownloading(false);
    }
  }

  async function signOut() {
    try {
      const response = await fetch(appUrl('/api/makerworld/logout'), { method: 'POST' });
      if (!response.ok) throw new Error(await errorMessage(response));
      setStatus({ authenticated: false });
    } catch (failure) {
      setDownloadError(failure instanceof Error ? failure.message : String(failure));
    }
  }

  const displayName = status.name || status.handle || status.account || 'Bambu Lab account';
  const is2D = detail?.design.designType === 1;
  const rawFiles = rawFilesOf(detail?.design);
  const profiles = detail ? profilesOf(detail) : [];
  const selectedProfile = profiles.find((profile) => profile.id === profileId) ?? null;
  const galleryVideos = (detail?.design.designExtension?.design_video ?? []).map((video) => video.url).filter((url): url is string => !!url);
  const galleryImages = detail
    ? ((selectedProfile?.pictures?.map((picture) => picture.url).filter(Boolean) as string[] | undefined)?.length
      ? selectedProfile!.pictures!.map((picture) => picture.url!).filter(Boolean)
      : selectedProfile?.cover ? [selectedProfile.cover] : detail.design.coverUrl ? [detail.design.coverUrl] : [])
    : [];
  const galleryMedia = [
    ...galleryVideos.map((url) => ({ kind: 'video' as const, url })),
    ...galleryImages.map((url) => ({ kind: 'image' as const, url })),
  ];
  const galleryItem = galleryMedia[galleryIndex] ?? galleryMedia[0];
  const galleryPoster = selectedProfile?.cover || detail?.design.coverUrl || '';
  const canLoadMore = feed === 'search' && hits.length < total && hits.length < 240;

  return <main className="makerworld-view" aria-label="MakerWorld" hidden={hidden}>
    <header className="mw-header">
      <div className="mw-brand"><span className="mw-brand-mark"><Glyph name="view" size={16} /></span><span>MakerWorld</span></div>
      <form className="mw-search" role="search" onSubmit={submitSearch}>
        <input className="text" type="search" placeholder="Search MakerWorld models…" aria-label="Search MakerWorld models" value={query} onChange={(e) => setQuery(e.target.value)} />
        <button type="submit" className="btn slant mw-search-btn" disabled={loading}>Search</button>
      </form>
      <div className="mw-account">
        {status.authenticated ? <>
          <span className="mw-account-name" title={status.account || displayName}><Avatar src={status.avatar} name={displayName} size={24} /><span>{displayName}</span></span>
          <button type="button" className="btn-ghost mw-signout" onClick={() => void signOut()}>Sign out</button>
        </> : <button type="button" className="btn btn-primary slant mw-signin" onClick={() => setLoginOpen(true)}>Sign in</button>}
        <a className="btn slant mw-open-link" href="https://makerworld.com/en" target="_blank" rel="noreferrer noopener"><Glyph name="external" /><span>Open on MakerWorld</span></a>
      </div>
    </header>
    <div className="mw-content" ref={contentRef}>
      {selectedId != null ? <section className="mw-detail" aria-label="Model details">
        <button type="button" className="btn-ghost mw-back" onClick={backToResults}><Glyph name="back" /><span>Back to results</span></button>
        {detailLoading && <div className="mw-state" role="status">Loading model details…</div>}
        {detailError && <div className="mw-state mw-state-error" role="alert">{detailError}</div>}
        {detail && !detailLoading && <>
          <div className="mw-detail-grid">
            <div className="mw-gallery">
              <div className="mw-gallery-main">
                {galleryItem?.kind === 'video'
                  ? <video className="mw-gallery-video" key={galleryItem.url} src={galleryItem.url} poster={galleryPoster || undefined} controls playsInline preload="metadata" />
                  : galleryItem?.url
                    ? <img src={galleryItem.url} alt={selectedProfile?.title ?? detail.design.title ?? 'MakerWorld model'} />
                    : <div className="mw-cover-fallback"><Glyph name="view" size={48} /></div>}
              </div>
              {galleryMedia.length > 1 && <div className="mw-gallery-thumbs" role="group" aria-label="Model pictures and videos">
                {galleryMedia.map((item, index) => <button type="button" key={`${item.kind}-${item.url}-${index}`} className={`mw-gallery-thumb${index === galleryIndex ? ' selected' : ''}`} aria-label={item.kind === 'video' ? `Video ${index + 1}` : `Picture ${index + 1}`} aria-pressed={index === galleryIndex} onClick={() => setGalleryIndex(index)}>
                  {item.kind === 'video'
                    ? <span className="mw-gallery-video-thumb">{galleryPoster && <img src={galleryPoster} alt="" loading="lazy" />}<span className="mw-video-play"><PlayIcon /></span></span>
                    : <img src={item.url} alt="" loading="lazy" />}
                </button>)}
              </div>}
            </div>
            <div className="mw-info">
              <div className="mw-title-row">
                <div>
                  <h1 className="mw-title">{detail.design.title ?? `MakerWorld model ${detail.design.id}`}</h1>
                  {detail.design.designCreator && <div className="mw-creator-line">
                    <Avatar src={detail.design.designCreator.avatar} name={detail.design.designCreator.name} size={22} />
                    <span>{detail.design.designCreator.name ?? detail.design.designCreator.handle}</span>
                    {detail.design.designCreator.certificated && <span className="mw-badge">Verified</span>}
                  </div>}
                </div>
                {detail.design.isStaffPicked && <span className="mw-badge mw-badge-accent">Staff pick</span>}
              </div>
              <div className="mw-stats">
                <span><DownloadIcon />{compact(detail.design.downloadCount)} downloads</span>
                <span><LikeIcon />{compact(detail.design.likeCount)} likes</span>
                <span>{compact(detail.design.printCount)} prints</span>
                {detail.design.license && <span className="mw-license" title={detail.design.license}>{detail.design.license}</span>}
              </div>
              {downloadError && <p className="mw-download-error" role="alert">{downloadError}</p>}
              {rawFiles.length > 0 && <div className="mw-raw-files">
                <div className="mw-profiles-head"><strong>Model files</strong><span>{rawFiles.length} file{rawFiles.length === 1 ? '' : 's'}</span></div>
                <div className="mw-raw-list">
                  {rawFiles.map((file) => <div className="mw-raw-row" key={file.unikey ?? file.modelName}>
                    <span className="mw-raw-type">{(file.modelType || file.modelName?.split('.').pop() || 'file').toUpperCase().slice(0, 5)}</span>
                    <span className="mw-raw-text"><strong>{file.modelName || file.modelFileName || 'Model file'}</strong><span>{[bytesText(file.modelSize), file.modelType?.toUpperCase()].filter(Boolean).join(' · ')}</span></span>
                    <button type="button" className="btn slant mw-raw-open" disabled={rawBusy != null || downloading} onClick={() => void openRawFile(file)}>{rawBusy && rawBusy === (file.unikey ?? file.modelName ?? 'file') ? 'Opening…' : 'Open'}</button>
                  </div>)}
                </div>
              </div>}
              {is2D
                ? <div className="mw-no-profiles">
                  <strong>2D laser / SVG project</strong>
                  <p>This MakerWorld model is a 2D laser-cutting (LAC) design, not a 3D print model, so PancakeSlicer can't open it in Prepare. Pick a 3D model to download and open, or view this one on MakerWorld.</p>
                  <div className="mw-download-actions">
                    <button type="button" className="btn slant" onClick={backToResults}>Browse 3D models</button>
                    <a className="btn slant mw-view-link" href={`https://makerworld.com/en/models/${detail.design.id}`} target="_blank" rel="noreferrer noopener"><Glyph name="external" /><span>View on MakerWorld</span></a>
                  </div>
                </div>
                : profiles.length === 0
                ? (rawFiles.length > 0 ? null : <div className="mw-no-profiles">
                  <strong>No print profiles</strong>
                  <p>This MakerWorld model doesn't include a ready-to-slice print profile (3MF), so there's nothing for Download and Open to import. Pick a model that has print files.</p>
                  <button type="button" className="btn slant" onClick={backToResults}>Browse other models</button>
                </div>)
                : <>
                  <div className="mw-profiles-head"><strong>Print files</strong><span>{profiles.length}{detail.totalInstances && detail.totalInstances > profiles.length ? ` of ${detail.totalInstances}` : ''} {profiles.length === 1 && !(detail.totalInstances && detail.totalInstances > 1) ? 'profile' : 'profiles'}</span></div>
                  <div className="mw-profiles" role="radiogroup" aria-label="Print files">
                    {profiles.map((instance) => {
                      const modelInfo = instance.extention?.modelInfo;
                      const plates = modelInfo?.plates?.length ?? 0;
                      const plateCount = plates || 1;
                      const time = durationText(instance.prediction);
                      const creatorName = instance.instanceCreator?.name || instance.creator?.name || instance.instanceCreator?.handle || instance.creator?.handle || '';
                      const ratingCount = Number(instance.ratingCount) || 0;
                      const rating = ratingCount > 0 ? (Number(instance.ratingScoreTotal) || 0) / ratingCount : 0;
                      const compat = modelInfo?.compatibility?.devProductName || '';
                      const others = (modelInfo?.otherCompatibility ?? []).map((c) => c.devProductName).filter(Boolean);
                      const isTop = instance.isDefault || instance.id === detail.design.defaultInstanceId;
                      return <button type="button" key={instance.id} role="radio" aria-checked={instance.id === profileId} className={`mw-profile${instance.id === profileId ? ' selected' : ''}`} onClick={() => { setProfileId(instance.id); setGalleryIndex(galleryVideos.length < galleryMedia.length ? galleryVideos.length : 0); setDownloadError(''); }}>
                        <span className="mw-profile-thumb">{instance.cover ? <img src={instance.cover} alt="" loading="lazy" /> : <Glyph name="view" size={20} />}</span>
                        <span className="mw-profile-text">
                          <span className="mw-profile-title-row">
                            <strong>{instance.title || `Profile ${instance.id}`}</strong>
                            {isTop && <span className="mw-badge mw-badge-accent">Top rated</span>}
                          </span>
                          <span className="mw-profile-meta">
                            {time && <span title="Estimated print time"><ClockIcon />{time}</span>}
                            <span title="Plates in this print profile"><PlatesIcon />{plateCount} {plateCount === 1 ? 'plate' : 'plates'}</span>
                            <span title="Downloads"><DownloadIcon />{compact(instance.downloadCount)} downloads</span>
                            <span title="Starts / prints"><PlayIcon />{compact(instance.printCount)} starts</span>
                          </span>
                          <span className="mw-profile-sub">
                            {creatorName && <span className="mw-profile-creator"><Avatar src={instance.instanceCreator?.avatar || instance.creator?.avatar} name={creatorName} size={16} /><span>{creatorName}</span></span>}
                            {ratingCount > 0 && <span className="mw-profile-rating" title={`${rating.toFixed(2)} average from ${ratingCount} ratings`}><StarIcon />{rating.toFixed(1)} ({compact(ratingCount)})</span>}
                            {compat && <span className="mw-badge" title={others.length ? `Also compatible with ${others.join(', ')}` : `For ${compat}`}>for {compat}</span>}
                            {instance.needAms && <span className="mw-badge">AMS</span>}
                            {(Number(instance.materialCnt) || 0) > 1 && <span className="mw-badge">{instance.materialCnt} colors</span>}
                          </span>
                        </span>
                      </button>;
                    })}
                  </div>
                  <div className="mw-download-box">
                    {!status.authenticated && <p className="mw-signin-note">Sign in with your Bambu Lab account to download models and open them in Prepare.</p>}
                    <div className="mw-download-actions">
                      <button type="button" className="btn btn-primary slant mw-download-btn" disabled={downloading || profileId == null} onClick={() => void downloadAndOpen()}>
                        {downloading ? 'Downloading…' : 'Download and Open'}
                      </button>
                      <a className="btn slant mw-view-link" href={`https://makerworld.com/en/models/${detail.design.id}`} target="_blank" rel="noreferrer noopener">
                        <Glyph name="external" /><span>View on MakerWorld</span>
                      </a>
                    </div>
                  </div>
                </>}
            </div>
          </div>
          {plainText(detail.design.summary) && <div className="mw-description">
            <h2>Description</h2>
            <p>{plainText(detail.design.summary)}</p>
          </div>}
        </>}
      </section> : <>
        <div className="mw-results-head">
          <div>
            <h1>{feed === 'foryou' ? 'For You' : committed ? `Results for “${committed}”` : 'Browse MakerWorld'}</h1>
            <p>{loading ? 'Loading models…' : feed === 'foryou' ? `${compact(hits.length)} For You picks loaded` : `${compact(total)} models available`}</p>
          </div>
          {error && <span className="mw-inline-error" role="alert">{error}</span>}
          {feed === 'foryou' && !loading && <button type="button" className="btn-ghost mw-refresh" onClick={() => void loadForYou(true)}>Refresh picks</button>}
        </div>
        {loading && hits.length === 0 ? <div className="mw-grid" aria-busy="true">{[0, 1, 2, 3, 4, 5, 6, 7].map((i) => <div key={i} className="mw-card mw-card-skeleton"><span className="mw-skel-cover" /><span className="mw-skel-line" /><span className="mw-skel-line short" /></div>)}</div>
          : !loading && hits.length === 0 && !error ? <div className="mw-state">{feed === 'foryou' ? 'The For You feed is empty right now. Try searching or refresh.' : 'No models found. Try a different search.'}</div>
            : <div className="mw-grid">
              {hits.map((hit) => <button type="button" key={hit.id} className="mw-card" onClick={() => void openDesign(hit.id)}>
                <span className="mw-cover">{hit.cover ? <img src={hit.cover} alt="" loading="lazy" /> : <span className="mw-cover-fallback"><Glyph name="view" size={32} /></span>}</span>
                <span className="mw-card-body">
                  <strong className="mw-card-title">{hit.title ?? `Model ${hit.id}`}</strong>
                  <span className="mw-card-creator"><Avatar src={hit.designCreator?.avatar} name={hit.designCreator?.name} size={20} /><span>{(hit.designCreator?.name ?? hit.designCreator?.handle ?? 'MakerWorld creator')}</span></span>
                  <span className="mw-card-stats"><span><DownloadIcon />{compact(hit.downloadCount)}</span><span><LikeIcon />{compact(hit.likeCount)}</span>{hit.designType === 1 && <span className="mw-badge">2D / Laser</span>}{hit.isStaffPicked && <span className="mw-badge mw-badge-accent">Pick</span>}</span>
                </span>
              </button>)}
            </div>}
        {feed === 'foryou' && selectedId == null && hits.length > 0 && forYouHasMore && <div ref={sentinelRef} className="mw-sentinel" aria-hidden="true" />}
        {feed === 'foryou' && loadingMore && <div className="mw-more" role="status">Loading more picks…</div>}
        {canLoadMore && !loading && <div className="mw-more"><button type="button" className="btn slant" disabled={loadingMore} onClick={() => void search(committed, hits.length, true)}>{loadingMore ? 'Loading…' : 'Load more models'}</button></div>}
      </>}
    </div>
    {loginOpen && <LoginDialog onClose={() => setLoginOpen(false)} onSignedIn={(next) => { setStatus(next); setLoginOpen(false); setDownloadError(''); }} />}
  </main>;
}
