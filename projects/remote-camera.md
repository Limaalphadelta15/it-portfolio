# Setting up a camera I view from abroad

I set up a Wi-Fi camera at a location in the UK and view it remotely from Moldova, using the Smart Life (Tuya) app.

```mermaid
flowchart LR
    C[Camera in the UK<br/>Wi-Fi] --> R[Home router] --> S((Tuya cloud)) --> P[Phone or tablet<br/>Smart Life app]
```

## What matters
- Most cameras like this join **2.4 GHz** Wi-Fi only, so connect them to that band; during pairing the phone may need to be on it too.
- Viewing from outside goes through the maker's cloud service, so no port forwarding on the router is needed.
- Use a strong, unique password and two-factor sign-in on the app, and keep firmware updated.
- Only film places you have permission to, and tell people who may be recorded.

I also turned an [old Galaxy tablet into a viewer](old-tablet-reuse.md) for a home camera.
