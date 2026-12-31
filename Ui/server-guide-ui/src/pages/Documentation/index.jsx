import { useState } from 'preact/hooks';
import { useTranslation } from 'react-i18next';
import { documentation } from './content';
import { nasSetupGuide } from './nas-setup-content';
import { LinkList } from './Shared.jsx';
import { NasSetupGuide } from './NasSetupGuide.jsx';
import './style.css';

function RecommendationList({ content, onOpenService }) {
	function item(service) {
		const details = content.services.find((entry) => entry.id === service.id);
		return (
			<li key={service.id}>
				<button class="documentation-service-link" type="button" onClick={() => onOpenService(service.id)}>
					{details?.name ?? service.id}
				</button>
				<p>{service.reason}</p>
			</li>
		);
	}

	return (
		<section class="documentation-panel" aria-labelledby="recommendations-title">
			<h2 id="recommendations-title">{content.recommendationsTitle}</h2>
			<p>{content.recommendationsIntro}</p>
			<ol class="recommendation-list">{content.orderedServices.map(item)}</ol>
			<h3>{content.otherServicesTitle}</h3>
			<ul class="recommendation-list other-services">{content.otherServices.map(item)}</ul>
			<aside class="documentation-callout">
				<h3>{content.securityNoteTitle}</h3>
				<p>{content.securityNote}</p>
			</aside>
		</section>
	);
}

function ServiceGuide({ service, labels }) {
	const optionalSections = service.notes.length > 0
		? [{ id: 'notes', title: labels.sections.notes, items: service.notes }]
		: [];
	const sections = [
		{ id: 'overview', title: labels.sections.overview, paragraphs: [service.overview, `${labels.access}: ${service.access}`, `${labels.port}: ${service.port}`] },
		{ id: 'setup', title: labels.sections.setup, items: service.setup },
		{ id: 'troubleshooting', title: labels.sections.troubleshooting, items: service.troubleshooting },
		...optionalSections,
		{ id: 'links', title: labels.sections.links, links: service.links },
	];

	return (
		<section id={`service-${service.id}`} class="service-documentation" aria-labelledby={`service-${service.id}-title`}>
			<h2 id={`service-${service.id}-title`}>{service.name}</h2>
			{sections.map((section) => (
				<section id={`service-${service.id}-${section.id}`} class="documentation-section" key={section.id}>
					<h3>{section.title}</h3>
					{section.paragraphs?.map((paragraph) => <p key={paragraph}>{paragraph}</p>)}
					{section.items && <ul>{section.items.map((item) => <li key={item}>{item}</li>)}</ul>}
					{section.links && <LinkList links={section.links} />}
				</section>
			))}
		</section>
	);
}

function ServiceSidebar({ content }) {
	return (
		<aside class="documentation-sidebar">
			<h2>{content.servicesTitle}</h2>
			<nav aria-label={content.serviceNav}>
				{content.services.map((service) => {
					const subsections = ['overview', 'setup', 'troubleshooting'];
					if (service.notes.length > 0) subsections.push('notes');
					subsections.push('links');
					return (
						<details key={service.id}>
							<summary>{service.name}</summary>
							<ul>
								{subsections.map((id) => (
									<li key={id}><a href={`#service-${service.id}-${id}`}>{content.sections[id]}</a></li>
								))}
							</ul>
						</details>
					);
				})}
			</nav>
		</aside>
	);
}

export function Documentation() {
	const { i18n } = useTranslation();
	const content = documentation[i18n.language.startsWith('fr') ? 'fr' : 'en'];
	const nasContent = nasSetupGuide[i18n.language.startsWith('fr') ? 'fr' : 'en'];
	const [tab, setTab] = useState('recommendations');

	function openService(serviceId) {
		setTab('services');
		window.requestAnimationFrame(() => {
			document.getElementById(`service-${serviceId}`)?.scrollIntoView({ behavior: 'smooth' });
		});
	}

	return (
		<div class="page documentation-page">
			<section class="page-heading">
				<p class="eyebrow">{content.eyebrow}</p>
				<h1>{content.title}</h1>
				<p>{content.intro}</p>
			</section>
			<div class="documentation-tabs" role="tablist" aria-label={content.title}>
				<button type="button" role="tab" aria-selected={tab === 'recommendations'} onClick={() => setTab('recommendations')}>
					{content.recommendationsTab}
				</button>
				<button type="button" role="tab" aria-selected={tab === 'services'} onClick={() => setTab('services')}>
					{content.servicesTab}
				</button>
				<button type="button" role="tab" aria-selected={tab === 'nas'} onClick={() => setTab('nas')}>
					{content.nasTab}
				</button>
			</div>
			{tab === 'recommendations' ? (
				<RecommendationList content={content} onOpenService={openService} />
			) : tab === 'services' ? (
				<div class="documentation-layout">
					<ServiceSidebar content={content} />
					<div class="documentation-guides">
						{content.services.map((service) => <ServiceGuide key={service.id} service={service} labels={content} />)}
					</div>
				</div>
			) : (
				<NasSetupGuide content={nasContent} />
			)}
		</div>
	);
}
