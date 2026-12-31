export function LinkList({ links }) {
	return (
		<ul class="documentation-links">
			{links.map(([label, url]) => (
				<li key={url}>
					<a href={url} target="_blank" rel="noreferrer">{label}</a>
				</li>
			))}
		</ul>
	);
}
