import { saveServerUrl, } from "../connections";
import { useState } from "preact/hooks";

export function serverUrlForm() {
  const [serverUrl, setServerUrl] = useState("");
  const [status, setStatus] = useState("");

  async function handleSave() {
    event.preventDefault()
    setStatus('');
    try {
      await saveServerUrl(serverUrl);
      setStatus("Saved");
    } catch (e) {
      setStatus(e instanceof Error ? e.message : 'Could not save server URL');
    }
  }
  return (
    <div>
      <input value={serverUrl} onInput={(e) => setServerUrl(e.currentTarget.value)} placeholder="ssh://username@nas-address" aria-label="NAS SSH address" required />
      <button onClick={handleSave}>Save</button>
      <p>{status}</p>
    </div>
  )
}

