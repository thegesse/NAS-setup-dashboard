import { useTranslation } from 'react-i18next';

export function Footer() {
	const { t } = useTranslation();

	return (
		<footer class="site-footer">
			<div>
				<h2>{t('footer.contact')}</h2>
				<a href="mailto:crowsserversetup@gmail.com">crowsserversetup@gmail.com</a>
			</div>
			<div>
				<h2>{t('footer.links')}</h2>
				<a href="https://github.com/thegesse" target="_blank" rel="noreferrer">{t('footer.github')}</a>
				<a href="https://github.com/thegesse/NAS-setup-dashboard" target="_blank" rel="noreferrer">{t('footer.repository')}</a>
			</div>
		</footer>
	);
}
