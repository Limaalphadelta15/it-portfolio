# Sharing files on a local network with Nginx

A read-only file share for devices on the same network, written for Arch Linux. Don't open this port to the internet.

1. Install Nginx and create a test file:

   ```bash
   sudo pacman -S nginx
   sudo install -d -m 755 /srv/lan-share /etc/nginx/conf.d
   echo "It works" | sudo tee /srv/lan-share/hello.txt
   ```

2. Create `/etc/nginx/conf.d/lan-share.conf`. Change the `allow` line to match your network:

   ```nginx
   server {
       listen 8080;
       root /srv/lan-share;
       autoindex on;
       allow 192.168.1.0/24;
       deny all;
   }
   ```

3. Check that the `http` block in `/etc/nginx/nginx.conf` contains this line, and add it if it is missing:

   ```nginx
   include /etc/nginx/conf.d/*.conf;
   ```

   The default configuration also has a welcome page on port 80 without the `allow` rule. Remove that `server` block if you don't need it.

4. Test the configuration, then start Nginx. The restart also loads the change if Nginx was already running:

   ```bash
   sudo nginx -t && sudo systemctl enable nginx && sudo systemctl restart nginx
   ```

5. On another device, open `http://SERVER-IP:8080/hello.txt`.

| Problem | Check |
|---|---|
| 403 Forbidden | Does `allow` match the network? Can Nginx read the files? |
| Timeout | Is the firewall blocking port 8080? Is the device on guest Wi-Fi? |
