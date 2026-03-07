# Future Integrations — Infra Tamagotchi

## Overview

The Infra Tamagotchi can be extended to receive events from multiple sources.
All integrations follow the same pattern:

```
Source → n8n (transform) → MQTT (standard payload) → Cardputer
```

---

## Infrastructure Monitoring

### Prometheus / Alertmanager

Alertmanager can send webhooks to n8n on alert firing/resolving.

```
Alertmanager → Webhook (n8n) → Transform → MQTT
```

**n8n Transform Example:**
```javascript
const alert = $input.first().json;
return [{
  json: {
    type: alert.status === 'resolved' ? 'recovery' : 'incident',
    level: alert.labels?.severity || 'warning',
    service: alert.labels?.service || 'infra',
    title: alert.annotations?.summary || alert.labels?.alertname,
    message: alert.annotations?.description || '',
    timestamp: alert.startsAt || new Date().toISOString(),
    persistent: alert.status === 'firing',
  }
}];
```

### Grafana Alerts

Grafana can send webhook notifications to n8n.

```
Grafana Alert Rule → Contact Point (Webhook) → n8n → MQTT
```

### Uptime Kuma

Uptime Kuma supports webhook notifications.

```
Uptime Kuma → Webhook → n8n → MQTT
```

**Transform:**
```javascript
const data = $input.first().json;
return [{
  json: {
    type: data.heartbeat?.status === 1 ? 'recovery' : 'incident',
    level: data.heartbeat?.status === 1 ? 'ok' : 'critical',
    service: data.monitor?.name?.toLowerCase() || 'unknown',
    title: `${data.monitor?.name} is ${data.heartbeat?.status === 1 ? 'UP' : 'DOWN'}`,
    message: data.heartbeat?.msg || '',
    timestamp: new Date().toISOString(),
    persistent: data.heartbeat?.status !== 1,
  }
}];
```

### Netdata

Netdata supports alarm notifications via webhook.

---

## DevOps / CI/CD

### GitHub Actions

Use GitHub webhook events for workflow completion.

```
GitHub → Webhook → n8n → MQTT
```

**Events of interest:**
- `workflow_run.completed` — Build/deploy finished
- `workflow_run.failure` — Build failed
- `deployment_status` — Deploy succeeded/failed

**Transform:**
```javascript
const event = $input.first().json;
const action = event.action;
const workflow = event.workflow_run;

if (workflow?.conclusion === 'failure') {
  return [{
    json: {
      type: 'incident',
      level: 'warning',
      service: 'ci',
      title: `Build failed: ${workflow.name}`,
      message: `Branch: ${workflow.head_branch}`,
      timestamp: workflow.updated_at,
      persistent: false,
    }
  }];
}

if (workflow?.conclusion === 'success') {
  return [{
    json: {
      type: 'recovery',
      level: 'ok',
      service: 'ci',
      title: `Build passed: ${workflow.name}`,
      timestamp: workflow.updated_at,
    }
  }];
}
```

### GitLab CI

Similar webhook approach for pipeline events.

### Deploy Events

Custom webhook from your deploy pipeline:
```json
{
  "type": "incident",
  "level": "warning",
  "service": "deploy",
  "title": "Deploy started: v2.4.1",
  "message": "Deploying to production",
  "timestamp": "2026-03-06T21:00:00Z",
  "persistent": true
}
```

Followed by recovery when deploy completes.

---

## Application-Level Events

### Worker Crash Detection

Monitor your worker processes via PM2 or systemd.

```
PM2 Watch Script → n8n Schedule → Check Process → MQTT
```

### Queue Backlog

Monitor RabbitMQ/Redis queue lengths:

```javascript
// n8n Code node — check queue depth
const response = await $http.get('http://rabbitmq:15672/api/queues/%2F/my-queue', {
  auth: { username: 'guest', password: 'guest' }
});

const messages = response.data.messages;
if (messages > 1000) {
  return [{
    json: {
      type: 'incident',
      level: messages > 5000 ? 'critical' : 'warning',
      service: 'worker',
      title: `Queue backlog: ${messages} messages`,
      message: 'Messages accumulating faster than processing',
      timestamp: new Date().toISOString(),
      persistent: true,
    }
  }];
}
```

### Redis Failure

Monitor Redis connectivity:
```javascript
// n8n Code node
try {
  await $http.get('http://redis:6379/ping'); // or use Redis node
  // No output = healthy
} catch (e) {
  return [{
    json: {
      type: 'incident',
      level: 'critical',
      service: 'redis',
      title: 'Redis connection failed',
      message: e.message,
      timestamp: new Date().toISOString(),
      persistent: true,
    }
  }];
}
```

### API Health Check

```javascript
// n8n Schedule (every 30s) → HTTP Request → Check
const endpoints = [
  { name: 'api', url: 'https://api.yourapp.com/health' },
  { name: 'web', url: 'https://yourapp.com' },
];

const results = [];
for (const ep of endpoints) {
  try {
    const res = await $http.get(ep.url, { timeout: 5000 });
    if (res.status !== 200) throw new Error(`Status ${res.status}`);
  } catch (e) {
    results.push({
      json: {
        type: 'incident',
        level: 'critical',
        service: ep.name,
        title: `${ep.name.toUpperCase()} health check failed`,
        message: e.message,
        timestamp: new Date().toISOString(),
        persistent: true,
      }
    });
  }
}
return results;
```

---

## Priority Matrix

| Integration | Difficulty | Value | Priority |
|-------------|-----------|-------|----------|
| CloudWatch Alarms | Low | High | **P0** |
| EC2 Metrics | Low | High | **P0** |
| Heartbeat | Trivial | High | **P0** |
| Uptime Kuma | Low | High | **P1** |
| GitHub Actions | Low | Medium | **P1** |
| Queue Backlog | Medium | High | **P1** |
| Prometheus | Medium | High | **P2** |
| Grafana Alerts | Medium | Medium | **P2** |
| Redis Monitor | Low | Medium | **P2** |
| Netdata | Medium | Low | **P3** |
| GitLab CI | Low | Low | **P3** |
