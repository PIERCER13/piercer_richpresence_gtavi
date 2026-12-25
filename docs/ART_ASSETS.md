# Using Discord Art Assets (optional)

By default, `piercer_richpresence_gtavi` uses HTTPS image links in `[images]`. That works out of the box, but Discord has to proxy external URLs on first fetch.

If you want **instant loading** and zero dependency on external hosts, upload your images directly to your Discord Application:

1. Open [discord.com/developers/applications](https://discord.com/developers/applications) and select your app.
2. Go to **Rich Presence → Art Assets → Add Image(s)**.
3. Upload square PNG images (`512x512` recommended) with these exact asset names:

| Asset name | Replaces |
|---|---|
| `gtavi_logo` | `images.logo` |
| `profile_professional` | `images.profile_0` |
| `profile_hardened` | `images.profile_1` |
| `profile_violent` | `images.profile_2` |
| `profile_sadistic` | `images.profile_3` |
| `profile_psycho` | `images.profile_4` |
| `profile_irredeemable` | `images.profile_5` |

4. In `piercer_richpresence_gtavi.ini`, swap the URLs for those asset names:

```ini
[images]
logo = gtavi_logo
logo_text = discord.gg/framezerodevelopment
profile_0 = profile_professional
profile_1 = profile_hardened
profile_2 = profile_violent
profile_3 = profile_sadistic
profile_4 = profile_psycho
profile_5 = profile_irredeemable
```

Note: newly uploaded assets can take up to 5–10 minutes to propagate on Discord's CDN.
