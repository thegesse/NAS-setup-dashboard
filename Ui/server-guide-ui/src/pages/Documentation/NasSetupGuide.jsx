import { LinkList } from './Shared.jsx';

export function NasSetupGuide({ content }) {
	return (
		<div class="documentation-layout">
			<aside class="documentation-sidebar">
				<h2>{content.title}</h2>
				<nav aria-label={content.navigation}>
					<details open>
						<summary>{content.title}</summary>
						<ul>
							{content.sections.map((section) => (
								<li key={section.id}><a href={`#nas-${section.id}`}>{section.title}</a></li>
							))}
						</ul>
					</details>
				</nav>
			</aside>
			<div class="documentation-guides">
				<section class="documentation-panel nas-guide-intro">
					<h2>{content.title}</h2>
					<p>{content.intro}</p>
				</section>
				{content.sections.map((section) => (
					<section id={`nas-${section.id}`} class="service-documentation nas-guide-section" key={section.id}>
						<h2>{section.title}</h2>
						{section.paragraphs?.map((paragraph) => <p key={paragraph}>{paragraph}</p>)}
						{section.code && <pre class="documentation-code"><code>{section.code}</code></pre>}
						{section.paragraphsAfterCode?.map((paragraph) => <p key={paragraph}>{paragraph}</p>)}
						{section.config && <pre class="documentation-code"><code>{section.config}</code></pre>}
						{section.items && <ul>{section.items.map((item) => <li key={item}>{item}</li>)}</ul>}
						{section.closing && <p>{section.closing}</p>}
						{section.links && <LinkList links={section.links} />}
					</section>
				))}
			</div>
		</div>
	);
}
