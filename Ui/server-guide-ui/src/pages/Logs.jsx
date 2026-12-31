import { useEffect, useRef, useState } from 'preact/hooks';
import { useTranslation } from 'react-i18next';
import { getBackendLogs } from '../services/api';

export function Logs() {
	const { t } = useTranslation();
	const [lines, setLines] = useState([]);
	const [error, setError] = useState('');
	const screenRef = useRef(null);
	const followOutput = useRef(true);

	useEffect(() => {
		let active = true;
		let timer;

		async function refreshLogs() {
			try {
				const result = await getBackendLogs();
				if (active) {
					setLines(Array.isArray(result) ? result : []);
					setError('');
				}
			} catch (requestError) {
				if (active) setError(requestError.message);
			}
			if (active) timer = window.setTimeout(refreshLogs, 1500);
		}

		refreshLogs();
		return () => {
			active = false;
			window.clearTimeout(timer);
		};
	}, []);

	useEffect(() => {
		if (followOutput.current && screenRef.current)
			screenRef.current.scrollTop = screenRef.current.scrollHeight;
	}, [lines, error]);

	function handleScroll(event) {
		const screen = event.currentTarget;
		followOutput.current =
			screen.scrollHeight - screen.scrollTop - screen.clientHeight < 32;
	}

	return (
		<div class="page">
			<section class="page-heading">
				<p class="eyebrow">{t('logs.eyebrow')}</p>
				<h1>{t('logs.title')}</h1>
				<p>{t('logs.description')}</p>
			</section>
			<div class="terminal-window">
				<div class="terminal-titlebar">
					<span>{t('logs.terminalLabel')}</span>
					<span class={error ? 'terminal-status offline' : 'terminal-status'}>
						{error ? t('logs.offline') : t('logs.live')}
					</span>
				</div>
				<div
					class="terminal-screen"
					ref={screenRef}
					onScroll={handleScroll}
					role="log"
					aria-live="off"
				>
					{error ? (
						<pre class="terminal-error">{error}</pre>
					) : lines.length > 0 ? (
						<pre>{lines.join('\n')}</pre>
					) : (
						<pre>{t('logs.waiting')}</pre>
					)}
				</div>
			</div>
			<p class="terminal-note">{t('logs.note', { count: lines.length })}</p>
		</div>
	);
}
