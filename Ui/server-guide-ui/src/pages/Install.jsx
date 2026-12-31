import { useEffect, useState } from 'preact/hooks';
import { useTranslation } from 'react-i18next';
import { ConnectionForm } from '../components/ConnectionForm';
import { ServiceCard } from '../components/ServiceCard';
import { useServerConnection } from '../connections/useServerConnection';
import {
	getInstalledIdsForTarget,
	getInstalledServices,
	getServices,
	installService,
} from '../services/api';

export function Install() {
	const { t } = useTranslation();
	const {
		serverUrl,
		updateServerUrl,
		loading: connectionLoading,
		error: connectionError,
	} = useServerConnection();
	const [services, setServices] = useState([]);
	const [installedIds, setInstalledIds] = useState(new Set());
	const [loading, setLoading] = useState(true);
	const [pageError, setPageError] = useState('');
	const [installedError, setInstalledError] = useState('');
	const [installingId, setInstallingId] = useState('');
	const [installErrors, setInstallErrors] = useState({});

	useEffect(() => {
		let active = true;
		getServices()
			.then((catalog) => {
				if (active && Array.isArray(catalog)) {
					setServices(catalog.filter((service) => service.name !== 'deletescript'));
				}
			})
			.catch((error) => {
				if (active) setPageError(error.message);
			})
			.finally(() => {
				if (active) setLoading(false);
			});
		return () => {
			active = false;
		};
	}, []);

	useEffect(() => {
		if (connectionLoading || !serverUrl) {
			setInstalledIds(new Set());
			return;
		}
		let active = true;
		getInstalledServices()
			.then((response) => {
				if (active) setInstalledIds(getInstalledIdsForTarget(response, serverUrl));
			})
			.catch((error) => {
				if (active) setInstalledError(error.message);
			});
		return () => {
			active = false;
		};
	}, [connectionLoading, serverUrl]);

	async function handleInstall(service) {
		if (!serverUrl || !window.confirm(t('install.confirm', {
			service: service.name,
			target: serverUrl,
		}))) return;

		const id = String(service.id);
		setInstallingId(id);
		setInstallErrors((current) => ({ ...current, [id]: '' }));
		try {
			await installService(service.id, serverUrl);
			setInstalledIds((current) => new Set([...current, id]));
		} catch (error) {
			setInstallErrors((current) => ({ ...current, [id]: error.message }));
		} finally {
			setInstallingId('');
		}
	}

	return (
		<div class="page">
			<section class="page-heading">
				<p class="eyebrow">{t('install.eyebrow')}</p>
				<h1>{t('install.title')}</h1>
				<p>{t('install.intro')}</p>
			</section>

			<section class="panel connection-panel">
				<h2>{t('connection.title')}</h2>
				<p>{t('connection.help')}</p>
				{connectionError && <p class="form-message error" role="alert">{connectionError}</p>}
				<ConnectionForm
					initialServerUrl={serverUrl}
					onServerUrlChange={updateServerUrl}
					locked={installingId !== ''}
				/>
				{serverUrl && <p class="connected-label">{t('connection.currentTarget', { target: serverUrl })}</p>}
			</section>

			{pageError && <p class="form-message error" role="alert">{pageError}</p>}
			{installedError && <p class="form-message error" role="status">{installedError}</p>}
			{loading ? (
				<p>{t('common.loading')}</p>
			) : services.length === 0 && !pageError ? (
				<p>{t('install.empty')}</p>
			) : (
				<div class="service-grid">
					{services.map((service) => {
						const id = String(service.id);
						return (
							<ServiceCard
								key={id}
								service={service}
								serverUrl={connectionLoading ? '' : serverUrl}
								installed={installedIds.has(id)}
								installing={installingId === id}
								installingAny={installingId !== ''}
								error={installErrors[id]}
								onInstall={handleInstall}
							/>
						);
					})}
				</div>
			)}
		</div>
	);
}
