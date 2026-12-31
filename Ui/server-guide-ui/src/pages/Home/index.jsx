import { useTranslation } from 'react-i18next';
import './style.css';

export function Home() {
	const { t } = useTranslation();

	return (
		<div class="page home-page">
			<section class="page-intro">
				<p class="eyebrow">{t('home.eyebrow')}</p>
				<h1>{t('home.title')}</h1>
				<p class="lead">{t('home.intro')}</p>
				<a class="button-link" href="/install">{t('home.openInstall')}</a>
			</section>
			<section class="guide-section">
				<h2>{t('home.hardwareTitle')}</h2>
				<p>{t('home.hardwareIntro')}</p>
				<ul>
					<li>{t('home.hardwareCpu')}</li>
					<li>{t('home.hardwareMemory')}</li>
					<li>{t('home.hardwareStorage')}</li>
					<li>{t('home.hardwareNetwork')}</li>
				</ul>
				<p>{t('home.oldHardware')}</p>
			</section>
			<section class="guide-section">
				<h2>{t('home.ubuntuTitle')}</h2>
				<ol>
					<li>{t('home.ubuntuStep1')}</li>
					<li>{t('home.ubuntuStep2')}</li>
					<li>{t('home.ubuntuStep3')}</li>
					<li>{t('home.ubuntuStep4')}</li>
				</ol>
			</section>
			<section class="guide-section">
				<h2>{t('home.networkTitle')}</h2>
				<p>{t('home.networkText')}</p>
				<pre><code>ssh username@server-address</code></pre>
				<p>{t('home.sshKeyText')}</p>
				<pre><code>ssh-keygen -t ed25519</code></pre>
				<p>{t('home.sshCopyText')}</p>
				<pre><code>ssh-copy-id username@server-address</code></pre>
			</section>
			<section class="guide-section">
				<h2>{t('home.servicesTitle')}</h2>
				<p>{t('home.servicesText')}</p>
				<p>{t('home.servicesExamples')}</p>
			</section>
			<section class="guide-section">
				<h2>{t('home.tipsTitle')}</h2>
				<ul>
					<li>{t('home.tipBackups')}</li>
					<li>{t('home.tipUpdates')}</li>
					<li>{t('home.tipSecurity')}</li>
					<li>{t('home.tipPower')}</li>
				</ul>
			</section>
		</div>
	);
}
