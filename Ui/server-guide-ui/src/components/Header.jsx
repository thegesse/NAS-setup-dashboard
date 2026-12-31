import { useEffect, useState } from 'preact/hooks';
import { useLocation } from 'preact-iso';
import { useTranslation } from 'react-i18next';
import i18n from '../i18n/i18n';
import { getBackendHealth } from '../services/api';

export function Header() {
	const { url } = useLocation();
	const { t } = useTranslation();
	const [backendOnline, setBackendOnline] = useState(false);

	useEffect(() => {
		let active = true;
		let timer;
		async function checkBackend() {
			try {
				await getBackendHealth();
				if (active) setBackendOnline(true);
			} catch {
				if (active) setBackendOnline(false);
			}
			if (active) timer = window.setTimeout(checkBackend, 5000);
		}
		checkBackend();
		return () => {
			active = false;
			window.clearTimeout(timer);
		};
	}, []);

	return (
		<header>
			<nav aria-label={t('navigation.label')}>
				<a href="/" class={url === '/' ? 'active' : ''}>{t('navigation.home')}</a>
				<a href="/documentation" class={url === '/documentation' ? 'active' : ''}>{t('navigation.documentation')}</a>
				<a href="/install" class={url === '/install' ? 'active' : ''}>{t('navigation.install')}</a>
				<a href="/dashboard" class={url === '/dashboard' ? 'active' : ''}>{t('navigation.dashboard')}</a>
				<a href="/logs" class={url === '/logs' ? 'active' : ''}>{t('navigation.logs')}</a>
			</nav>
			<div class="header-status">
				<div class="language-switch" aria-label={t('navigation.language')}>
					<button type="button" class={i18n.language.startsWith('en') ? 'active' : ''} aria-pressed={i18n.language.startsWith('en')} onClick={() => i18n.changeLanguage('en')}>EN</button>
					<button type="button" class={i18n.language.startsWith('fr') ? 'active' : ''} aria-pressed={i18n.language.startsWith('fr')} onClick={() => i18n.changeLanguage('fr')}>FR</button>
				</div>
				<span class={backendOnline ? 'api-indicator online' : 'api-indicator'}>
					{backendOnline ? t('navigation.backendOnline') : t('navigation.backendOffline')}
				</span>
			</div>
		</header>
	);
}
