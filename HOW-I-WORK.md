# How I like doing things

## Troubleshooting

1. Ask what changed and what exactly happens.
2. Test from the inside out: cable, address, router, internet, DNS, application.
3. Change one thing at a time, then test again.
4. Write down the cause and the fix.

In my [phone lab](projects/phone-system-lab.md), a menu option hung up instead of ringing. The logs showed that the call routing was correct and that the phone itself kept losing its registration. Checking first stopped me from changing settings that were already right.

## Changing a system

- Back up first and know how to go back.
- Test somewhere safe before touching the real system.
- Open only the access that is needed.
- Keep passwords and keys out of repositories.

## Writing things down

- Short sentences, tables for settings, and commands that can be copied.
- Separate what I tested from what I only read or assume.
- List what is unfinished, so the next person isn't surprised.

I got used to this on hotel night shifts, where the morning team depended on my handover: the issue, what I did, its status and what to follow up.

## Using AI tools

I use AI assistants often, for research, drafting, code and review. In these projects I set the goal and limits, make the decisions and check the results before I rely on them. Where AI wrote most of the code, the project page says so.

## How I learn

```mermaid
flowchart LR
    A[Try it on my own machine or a VM] --> B[Something breaks]
    B --> C[Read the error and logs]
    C --> D[Search, and ask AI tools]
    D --> E[Change one thing and test]
    E --> F[Write down the fix]
    F --> A
```
