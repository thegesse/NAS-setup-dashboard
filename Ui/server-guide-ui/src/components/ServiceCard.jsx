import { useState } from 'preact/hooks';
import { useTranslation } from 'react-i18next';
import { getServiceById } from '../services/api';

export function ServiceCard({ service, serverUrl, installed, installing, installingAny, error, onInstall }) {
	const { t } = useTranslation();
	const [details, setDetails] = useState(null);
	const [detailsLoading, setDetailsLoading] = useState(false);
	const [detailsError, setDetailsError] = useState('');
	const serviceKey = String(service.name ?? '').toLowerCase();
	const description = t(`services.${serviceKey}.description`, {
		defaultValue: service.description || t('install.descriptionMissing'),
	});
	const access = t(`services.${serviceKey}.access`, {
		defaultValue: service.access || t('install.accessMissing'),
	});
	const hasInstallScript = (service.scripts ?? []).some(
		(script) => script.path && script.type,
	);
	const disabled = !serverUrl || !hasInstallScript || installed || installingAny;

	async function toggleDetails() {
		if (details) {
			setDetails(null);
			return;
		}
		setDetailsLoading(true);
		setDetailsError('');
		try {
			setDetails(await getServiceById(service.id));
		} catch (requestError) {
			setDetailsError(requestError.message);
		} finally {
			setDetailsLoading(false);
		}
	}

	return (
		<article class="service-card">
			<div class="service-card-heading">
				<div>
					<h2>{service.name}</h2>
					<p>{description}</p>
				</div>
				{installed && <span class="status-pill">{t('install.installed')}</span>}
			</div>
			<div class="service-access">
				<strong>{t('install.accessLabel')}</strong>
				<p>{access}</p>
			</div>
			{Array.isArray(service.tags) && service.tags.length > 0 && (
				<ul class="tag-list" aria-label={t('install.categories')}>
					{service.tags.map((tag) => <li key={tag}>{tag}</li>)}
				</ul>
			)}
			{!hasInstallScript && <p class="muted">{t('install.notConfigured')}</p>}
			{error && <p class="form-message error" role="alert">{error}</p>}
			{detailsError && <p class="form-message error" role="alert">{detailsError}</p>}
			<button class="button-secondary details-button" type="button" onClick={toggleDetails} disabled={detailsLoading}>
				{detailsLoading ? t('install.loadingDetails') : details ? t('install.hideDetails') : t('install.showDetails')}
			</button>
			{details && (
				<div class="catalog-details">
					<p><strong>{t('install.scriptTypes')}</strong> {details.scripts?.filter((script) => script.type && script.path).map((script) => script.type).join(', ') || t('install.noScripts')}</p>
					<p><strong>{t('install.healthMethod')}</strong> {details.health_check?.type || t('install.notConfiguredShort')}</p>
				</div>
			)}
			<button
				type="button"
				disabled={disabled}
				onClick={() => onInstall(service)}
			>
				{installing ? t('install.installing') : installed ? t('install.installed') : t('install.installButton')}
			</button>
		</article>
	);
}
