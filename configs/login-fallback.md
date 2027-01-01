# Example: login screen with a fallback

File: `/etc/greetd/config.toml`

```toml
[terminal]
vt = 1

[default_session]
command = "/usr/local/bin/greeter-launcher"
user = "greeter"
```

File: `/usr/local/bin/greeter-launcher` (simplified)

```sh
#!/bin/sh
NEW=/usr/local/bin/my-greeter          # example name
OLD=/usr/local/bin/original-greeter    # the one that already works

if [ -x "$NEW" ]; then
    "$NEW" && exit 0                   # success
fi
exec "$OLD"                            # missing or failed: use the original
```

Before restarting: back up the old config, keep a text console available, and know the command that restores it. A real launcher also needs a time limit for a screen that hangs.
