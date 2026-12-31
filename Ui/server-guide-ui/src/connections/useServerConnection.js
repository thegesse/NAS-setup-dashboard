import { useEffect, useState } from 'preact/hooks';
import { getSavedServerUrl } from './index';

export function useServerConnection() {
	const [serverUrl, setServerUrl] = useState('');
	const [loading, setLoading] = useState(true);
	const [error, setError] = useState('');

	useEffect(() => {
		let active = true;
		getSavedServerUrl()
			.then((value) => {
				if (active) setServerUrl(value);
			})
			.catch((requestError) => {
				if (active) setError(requestError.message);
			})
			.finally(() => {
				if (active) setLoading(false);
			});
		return () => {
			active = false;
		};
	}, []);

	function updateServerUrl(value) {
		setServerUrl(value);
		setError('');
	}

	return { serverUrl, updateServerUrl, loading, error };
}
