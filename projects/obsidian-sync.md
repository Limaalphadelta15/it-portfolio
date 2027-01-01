# Syncing my notes with Cloudflare R2

**Goal:** keep my Obsidian notes in step across devices for free, without relying on OneDrive.

I moved my vault off OneDrive with `rclone`, created a Cloudflare R2 bucket and set up the Remotely Save plugin in Obsidian.

```mermaid
flowchart LR
    A[Obsidian on laptop<br/>Remotely Save] <-->|sync| B[(Private R2 bucket)]
    C[Obsidian on another device<br/>Remotely Save] <-->|sync| B
```

## Steps

1. In the Cloudflare dashboard, open **R2** and create a private bucket. R2 asks for a payment method even for the free tier.
2. Create an API token limited to that bucket, with read and write access only.
3. In Obsidian, install **Remotely Save** from community plugins.
4. Choose **S3 or compatible** and enter the endpoint, bucket name, access key and secret.
5. Test the connection, sync one device first, then add the others.
6. Turn on scheduled sync and sync on startup so it runs by itself.

## Cost
The free tier covers 10 GB of storage, 1 million write-type and 10 million read-type requests a month, with no download fees. Beyond that it is charged.

## Keeping it safe
- The keys stay on my devices and are never put in Git.
- Sync is not a backup: a deletion can sync too, so keep a separate copy.
