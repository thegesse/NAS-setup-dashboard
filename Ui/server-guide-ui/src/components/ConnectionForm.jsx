import { useEffect, useState } from 'preact/hooks';
import { useTranslation } from 'react-i18next';
import { checkSsh, saveServerUrl } from '../connections';

export function ConnectionForm({ initialServerUrl, onServerUrlChange, locked = false }) {
	const { t } = useTranslation();
	const [serverUrl, setServerUrl] = useState(initialServerUrl);
	const [busy, setBusy] = useState('');
	const [message, setMessage] = useState('');
	const [isError, setIsError] = useState(false);
	useEffect(() => setServerUrl(initialServerUrl), [initialServerUrl]);

	async function handleCheck(event) {
		event.preventDefault();
		if (locked) return;
		setBusy('check');
		setMessage('');
		setIsError(false);
		try {
			await checkSsh(serverUrl);
			setMessage(t('connection.checkSuccess'));
		} catch (error) {
			setMessage(error.message);
			setIsError(true);
		} finally {
			setBusy('');
		}
	}

	async function handleSave(event) {
		event.preventDefault();
		if (locked) return;
		setBusy('save');
		setMessage('');
		setIsError(false);
		try {
			const savedUrl = serverUrl.trim();
			await saveServerUrl(savedUrl);
			onServerUrlChange(savedUrl);
			setMessage(t('connection.saveSuccess'));
		} catch (error) {
			setMessage(error.message);
			setIsError(true);
		} finally {
			setBusy('');
		}
	}

	return (
		<form class="connection-form" onSubmit={handleSave}>
			<label for="server-url">{t('connection.serverUrl')}</label>
			<div class="connection-row">
				<input
					id="server-url"
					type="text"
					value={serverUrl}
					onInput={(event) => setServerUrl(event.currentTarget.value)}
					placeholder="ssh://username@nas-address"
					autocomplete="off"
					disabled={locked}
					required
				/>
				<button type="button" class="button-secondary" onClick={handleCheck} disabled={locked || !serverUrl.trim() || Boolean(busy)}>
					{busy === 'check' ? t('connection.checking') : t('connection.check')}
				</button>
				<button type="submit" disabled={locked || !serverUrl.trim() || Boolean(busy)}>
					{busy === 'save' ? t('connection.saving') : t('connection.save')}
				</button>
			</div>
			<p class={isError ? 'form-message error' : 'form-message'} role="status">{message}</p>
		</form>
	);
}
