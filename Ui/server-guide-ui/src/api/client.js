const API_BASE_URL = import.meta.env.VITE_API_BASE_URL ?? '';

export async function apiRequest(path, options = {}) {
	let response;
	try {
		response = await fetch(`${API_BASE_URL}${path}`, options);
	} catch {
		throw new Error('Could not reach the dashboard API. Is it running?');
	}

	const result = await response.json().catch(() => null);
	if (!response.ok) {
		throw new Error(
			result?.error ?? result?.status ?? `Request failed (${response.status})`,
		);
	}
	return result;
}

export function postJson(path, data) {
	return apiRequest(path, {
		method: 'POST',
		headers: { 'Content-Type': 'application/json' },
		body: JSON.stringify(data),
	});
}
