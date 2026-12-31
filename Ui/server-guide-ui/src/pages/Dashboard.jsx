import { useEffect, useState } from 'preact/hooks';
import { useTranslation } from 'react-i18next';
import { ConnectionForm } from '../components/ConnectionForm';
import { useServerConnection } from '../connections/useServerConnection';
import {
	getInstalledIdsForTarget,
	getInstalledServices,
	getServices,
	checkInstalledService,
	uninstallService,
} from '../services/api';

export function Dashboard() {
	const { t } = useTranslation();
	const {
		serverUrl,
		updateServerUrl,
		loading: connectionLoading,
		error: connectionError,
	} = useServerConnection();
	const [services, setServices] = useState([]);
	const [installedIds, setInstalledIds] = useState(new Set());
	const [loading, setLoading] = useState(false);
	const [error, setError] = useState('');
	const [refreshKey, setRefreshKey] = useState(0);
	const [deletingId, setDeletingId] = useState('');
	const [deleteErrors, setDeleteErrors] = useState({});
	const [healthUrls, setHealthUrls] = useState({});
	const [healthResults, setHealthResults] = useState({});

	useEffect(() => {
		if (!serverUrl || connectionLoading) return;
		let active = true;
		setLoading(true);
		setError('');
		Promise.all([getServices(), getInstalledServices()])
			.then(([catalog, installed]) => {
				if (!active) return;
				setServices(Array.isArray(catalog) ? catalog : []);
				setInstalledIds(getInstalledIdsForTarget(installed, serverUrl));
			})
			.catch((requestError) => {
				if (active) setError(requestError.message);
			})
			.finally(() => {
				if (active) setLoading(false);
			});
		return () => {
			active = false;
		};
	}, [connectionLoading, serverUrl, refreshKey]);

	const installedServices = services.filter((service) =>
		installedIds.has(String(service.id)),
	);

	async function handleUninstall(service) {
		if (!window.confirm(t('dashboard.confirmRemove', {
			service: service.name,
			target: serverUrl,
		}))) return;

		const id = String(service.id);
		setDeletingId(id);
		setDeleteErrors((current) => ({ ...current, [id]: '' }));
		try {
			await uninstallService(service.id, serverUrl);
			setInstalledIds((current) => {
				const next = new Set(current);
				next.delete(id);
				return next;
			});
		} catch (requestError) {
			setDeleteErrors((current) => ({ ...current, [id]: requestError.message }));
		} finally {
			setDeletingId('');
		}
	}

	async function handleHealthCheck(event, service) {
		event.preventDefault();
		const id = String(service.id);
		const url = healthUrls[id] ?? '';
		setHealthResults((current) => ({ ...current, [id]: { loading: true, message: '' } }));
		try {
			const result = await checkInstalledService(service.name, url);
			setHealthResults((current) => ({
				...current,
				[id]: { loading: false, healthy: true, message: result.status },
			}));
		} catch (requestError) {
			setHealthResults((current) => ({
				...current,
				[id]: { loading: false, healthy: false, message: requestError.message },
			}));
		}
	}

	return (
		<div class="page">
			<section class="page-heading">
				<p class="eyebrow">{t('dashboard.eyebrow')}</p>
				<h1>{t('dashboard.title')}</h1>
				<p>{t('dashboard.intro')}</p>
			</section>

			{connectionLoading ? (
				<p>{t('common.loading')}</p>
			) : !serverUrl ? (
				<section class="panel connection-panel">
					<h2>{t('dashboard.notLinked')}</h2>
					<p>{t('dashboard.linkPrompt')}</p>
					{connectionError && <p class="form-message error" role="alert">{connectionError}</p>}
					<ConnectionForm
						initialServerUrl=""
						onServerUrlChange={updateServerUrl}
					/>
				</section>
			) : (
				<section class="dashboard-services">
					<div class="section-heading">
						<div>
							<h2>{t('dashboard.serverServices')}</h2>
							<p>{t('connection.currentTarget', { target: serverUrl })}</p>
						</div>
						<button class="button-secondary" type="button" onClick={() => setRefreshKey((key) => key + 1)}>
							{t('common.refresh')}
						</button>
					</div>
					{error && <p class="form-message error" role="alert">{error}</p>}
					{loading ? (
						<p>{t('common.loading')}</p>
					) : installedServices.length === 0 && !error ? (
						<p class="empty-state">{t('dashboard.noServices')}</p>
					) : (
						<div class="service-grid">
							{installedServices.map((service) => (
								<article class="service-card" key={service.id}>
									<div class="service-card-heading">
										<div>
											<h3>{service.name}</h3>
											<p>{t(`services.${String(service.name).toLowerCase()}.description`, {
												defaultValue: service.description || t('install.descriptionMissing'),
											})}</p>
										</div>
										<span class="status-pill">{t('install.installed')}</span>
									</div>
									{deleteErrors[String(service.id)] && (
										<p class="form-message error" role="alert">{deleteErrors[String(service.id)]}</p>
									)}
									<button
										class="button-danger"
										type="button"
										disabled={Boolean(deletingId)}
										onClick={() => handleUninstall(service)}
									>
										{deletingId === String(service.id)
											? t('dashboard.removing')
											: t('dashboard.removeService')}
									</button>
									<form class="service-health-form" onSubmit={(event) => handleHealthCheck(event, service)}>
										<label for={`health-url-${service.id}`}>{t('health.urlLabel')}</label>
										<div class="connection-row">
											<input
												id={`health-url-${service.id}`}
												type="url"
												value={healthUrls[String(service.id)] ?? ''}
												placeholder="http://server-address:port"
												onInput={(event) => {
												const value = event.currentTarget.value;
												setHealthUrls((current) => ({ ...current, [String(service.id)]: value }));
											}}
												required
											/>
											<button type="submit" class="button-secondary" disabled={healthResults[String(service.id)]?.loading}>
												{healthResults[String(service.id)]?.loading ? t('health.checking') : t('health.check')}
											</button>
										</div>
										{healthResults[String(service.id)]?.message && (
											<p class={healthResults[String(service.id)].healthy ? 'form-message' : 'form-message error'} role="status">
												{healthResults[String(service.id)].message}
											</p>
										)}
									</form>
								</article>
							))}
						</div>
					)}
				</section>
			)}
		</div>
	);
}
