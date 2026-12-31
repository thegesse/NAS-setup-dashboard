import { apiRequest, postJson } from '../api/client';
import { toSshTarget } from '../connections';

export function getServices() {
	return apiRequest('/api/v1/services');
}

export function getServiceById(serviceId) {
	return apiRequest(`/api/v1/services/${encodeURIComponent(serviceId)}`);
}

export function getInstalledServices() {
	return apiRequest('/api/v1/services/installed');
}

export function installService(serviceId, serverUrl) {
	return postJson('/api/v1/setups', {
		service_id: Number(serviceId),
		ssh_target: toSshTarget(serverUrl),
	});
}

export function uninstallService(serviceId, serverUrl) {
	return apiRequest(`/api/v1/services/${encodeURIComponent(serviceId)}`, {
		method: 'DELETE',
		headers: { 'Content-Type': 'application/json' },
		body: JSON.stringify({ ssh_target: toSshTarget(serverUrl) }),
	});
}

export function getBackendLogs() {
	return apiRequest('/api/v1/logs');
}

export function getBackendHealth() {
	return apiRequest('/api/v1/health');
}

export function checkInstalledService(serviceName, url) {
	return postJson('/api/v1/services/health/check', {
		service_name: serviceName,
		url: url.trim(),
	});
}

export function getInstalledIdsForTarget(installedResponse, serverUrl) {
	const sshTarget = toSshTarget(serverUrl);
	const target = installedResponse?.targets?.find(
		(entry) => entry.type === 'nas' && entry.ssh_target === sshTarget,
	);
	return new Set((target?.service_ids ?? []).map(String));
}
