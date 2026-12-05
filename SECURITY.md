# Security Policy

## Supported versions

ArgusCore has no maintained release branches. Security fixes go into the latest commit on `main`, so please update to it before reporting.

## Reporting a vulnerability

**Please do not open a public issue for security problems.**

Report them privately through GitHub instead: open the **Security** tab of this repository and click **Report a vulnerability**. Only the maintainers can see the report.

Please include:

- which part is affected (worldserver, bnetserver, login REST service, database scripts, tools)
- the commit hash you tested (`git log -1 --format="%H"`)
- steps to reproduce, or a proof of concept
- what an attacker can do with it

You should get a first reply within 7 days. Once a fix is merged we will credit you in the commit and the release notes, unless you would rather stay anonymous.

## Scope

In scope:

- crashes or hangs a client or remote host can trigger (malformed packets, opcode handling)
- authentication or session bypasses on the bnet, login or world ports
- SQL injection or other ways to change data you should not reach
- ways for a normal account to gain GM or console rights

Out of scope (please use the normal issue tracker):

- gameplay bugs and in-game exploits such as duplication, wall climbing or broken quests
- problems that need access to the server's console, config files or database
- issues in third-party dependencies that are already public (but do tell us if ArgusCore needs an update)
