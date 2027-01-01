# Practice helpdesk (in progress)

**Goal:** recreate common Microsoft Entra ID sign-in problems and handle each one as a ticket.

**Status:** the Jira service desk, four practice tickets and a draft runbook are prepared, with an AI assistant. The Entra ID tenant is not set up yet, and no scenario has been run.

## Planned flow

```mermaid
flowchart LR
    U[Test user cannot sign in] --> T[Jira ticket]
    T --> L[Check Entra sign-in logs]
    L --> R[Match error code in runbook]
    R --> F[Fix and test sign-in]
    F --> D[Record cause and fix]
```

## Scenarios

| Ticket | Problem |
|---|---|
| 1 | Wrong password |
| 2 | Account disabled |
| 3 | User not assigned to an app |
| 4 | New phone, cannot pass multi-factor authentication |
