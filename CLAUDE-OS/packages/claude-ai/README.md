# claude-ai — optional Claude assistant

Off and blocked after installation. Nothing is sent anywhere until:

1. an administrator stores an Anthropic API key (CLAUDE AI Settings, or
   `echo KEY | pkexec /usr/lib/claude-ai/claude-ai-admin set-key`),
2. an administrator turns the service on (`claude-ai-admin enable`), and
3. the user gives their own consent in AI Settings.

| Piece | What it is |
|---|---|
| `claude-ai.service` | `/usr/lib/claude-ai/claude-ai-daemon`, user `claude-ai`, heavily sandboxed; socket `/run/claude-ai/ai.sock` (local users only, rate-limited) |
| API key | `/etc/claude-os/ai/api-key`, root-only (0600); handed to the service with systemd `LoadCredential`, never readable by apps or users |
| `claude-ai-block.service` | while `/etc/claude-os/ai/disabled` exists: nftables table `claude_ai_block` rejects all traffic of user `claude-ai` |
| `claude-ai-admin` | root helper (polkit `org.claudeos.ai-admin`): `enable`, `disable`, `set-key`, `delete-key`, `status` |
| `/etc/claude-os/ai/config.json` | `model` (default `claude-opus-5-5`), `effort`, `max_tokens`, `requests_per_hour` |

**Turn off completely** (`disable`): stops and masks the service, creates the
flag file and loads the firewall block. **Remove entirely**: `sudo apt purge
claude-ai` (the rest of CLAUDE OS does not depend on it).

The service logs only who asked and how long the question was, never the
content. Questions are sent to Anthropic's API under the key owner's account
and Anthropic's terms.
