# DNS problems on Linux

**Typical sign:** `ping 1.1.1.1` works, but websites don't open.

1. See which DNS servers are in use:

   ```bash
   resolvectl status
   ```

2. Compare your normal DNS with a public server:

   ```bash
   resolvectl query example.com
   dig @1.1.1.1 example.com
   ```

   If only the second one works, the problem is in your own DNS setup: the configured server, systemd-resolved or a VPN.

3. Clear the cache:

   ```bash
   sudo resolvectl flush-caches
   ```

4. If one browser still opens the old address, restart it. Browsers keep their own DNS cache.

5. If only company or VPN names fail, check that the VPN is connected and see which DNS server it uses.
