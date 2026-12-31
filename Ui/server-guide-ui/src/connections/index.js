import { apiRequest, postJson } from '../api/client';

export function getSavedServerUrl() {
	return apiRequest('/api/v1/connections/ssh').then((result) => result?.server_url ?? '');
}

export async function saveServerUrl(serverUrl) {
	const value = serverUrl.trim();
	return postJson('/api/v1/connections/ssh/save', {
		server_url: value,
	});
}

export function checkSsh(serverUrl) {
	return postJson('/api/v1/connections/ssh/check', {
		server_url: serverUrl.trim(),
	});
}

export function toSshTarget(serverUrl) {
	return serverUrl.trim().replace(/^ssh:\/\//i, '');
}
