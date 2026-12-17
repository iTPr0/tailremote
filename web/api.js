import { localizeError, localizeUnexpectedResponse } from './i18n.js';

let authFreshUntil = 0;
let authBypassUntil = 0;
export function authIsFresh() {
  return Date.now() < authFreshUntil || Date.now() < authBypassUntil;
}
export function bypassAuthOnce() {
  authBypassUntil = Date.now() + 10000;
}
function noteAuthAccepted() {
  authFreshUntil = Date.now() + 5000;
}

export async function api(path, method = 'GET', body) {
  if (method === 'GET' && path === '/api/status' && body === undefined && window.__trInitialStatus) {
    const initial = window.__trInitialStatus;
    window.__trInitialStatus = null;
    return initial;
  }
  let response;
  if (method === 'GET' && path === '/api/status' && body === undefined && window.__trStatusFetch) {
    const prefetched = window.__trStatusFetch;
    window.__trStatusFetch = null;
    response = await prefetched;
  } else {
    response = await fetch(path, {
      method,
      cache: 'no-store',
      headers: body === undefined ? {} : { 'Content-Type': 'application/json' },
      body: body === undefined ? undefined : JSON.stringify(body),
    });
  }
  const text = await response.text();
  let data;
  try {
    data = text ? JSON.parse(text) : {};
  } catch {
    throw new Error(localizeUnexpectedResponse(response.status));
  }
  if (data && data.approvalPending) {
    noteAuthAccepted();
    const error = new Error(localizeError(data.error, data.code, response.status));
    error.status = response.status;
    error.code = data.code;
    error.approvalPending = true;
    throw error;
  }
  if (!response.ok) {
    const error = new Error(localizeError(data.error, data.code, response.status));
    error.status = response.status;
    error.code = data.code;
    error.authRequired = Boolean(data.authRequired);
    error.approvalPending = Boolean(data.approvalPending);
    error.approvalDenied = Boolean(data.approvalDenied);
    throw error;
  }
  if (method === 'POST' && path === '/api/auth') noteAuthAccepted();
  return data;
}
