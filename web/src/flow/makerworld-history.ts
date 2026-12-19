export const MAKERWORLD_HISTORY_KEY = '__pancakeMakerWorldModel';
export const MAKERWORLD_TAB_KEY = '__pancakeMakerWorldTab';

let detailOpen = false;

export function setMakerWorldDetailOpen(open: boolean) {
  detailOpen = open;
}

export function makerWorldHistoryState(state: unknown): Record<string, unknown> {
  return state && typeof state === 'object' ? state as Record<string, unknown> : {};
}

export function makerWorldModelId(state: unknown): number | null {
  const id = makerWorldHistoryState(state)[MAKERWORLD_HISTORY_KEY];
  return typeof id === 'number' && id > 0 ? id : null;
}

export function makerWorldTabFlag(state: unknown): boolean {
  return makerWorldHistoryState(state)[MAKERWORLD_TAB_KEY] === 'makerworld';
}

export function makerWorldTabFromHistory(): boolean {
  return makerWorldTabFlag(history.state);
}

export function setMakerWorldTabHistory(active: boolean) {
  const state = makerWorldHistoryState(history.state);
  const has = state[MAKERWORLD_TAB_KEY] === 'makerworld';
  if (active === has) return;
  const next = { ...state };
  if (active) next[MAKERWORLD_TAB_KEY] = 'makerworld';
  else delete next[MAKERWORLD_TAB_KEY];
  history.replaceState(Object.keys(next).length ? next : null, '');
}

export function isMakerWorldHistoryPop(state: unknown): boolean {
  return makerWorldModelId(state) != null || makerWorldTabFlag(state) || detailOpen;
}
