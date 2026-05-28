# Backend Contract

The Unreal plugin calls a merchant-controlled backend endpoint. That backend is responsible for creating MakePay checkout sessions and granting entitlements after webhook verification.

## Request

```json
{
  "externalId": "order_123",
  "amountMinor": 999,
  "currency": "USD",
  "description": "Starter credit pack",
  "customerEmail": "player@example.com",
  "successUrl": "mygame://makepay/return?external_id=order_123",
  "cancelUrl": "mygame://makepay/cancel?external_id=order_123",
  "metadataJson": "{\"playerId\":\"player_123\"}"
}
```

## Response

```json
{
  "checkoutUrl": "https://checkout.makepay.io/pay/example",
  "sessionId": "session_123",
  "paymentId": "payment_123",
  "externalId": "order_123",
  "expiresAt": "2026-05-29T12:00:00Z"
}
```

## Entitlements

The backend should:

- authenticate the player before creating checkout;
- store `externalId`, player ID, amount, currency, SKU, and entitlement type;
- verify the paid MakePay webhook;
- grant the entitlement idempotently;
- expose a player-safe entitlement/status endpoint that Unreal clients can poll.
