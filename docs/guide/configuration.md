# Configuration Reference

Every Quantra application is configured via a `quantra.config.json` file placed in the root directory.

---

## Example `quantra.config.json`

```json
{
  "name": "my-app",
  "title": "My Desktop Application",
  "width": 1024,
  "height": 720,
  "minWidth": 400,
  "minHeight": 300,
  "resizable": true,
  "frameless": false,
  "devTools": true,
  "devUrl": "http://localhost:5173",
  "distPath": "dist",
  "customSchemeHost": "app.localhost"
}
```

---

## Properties Reference

| Property | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `name` | `string` | `"quantra-app"` | Machine-readable project identifier used for binary output naming. |
| `title` | `string` | `"Quantra Application"` | Default window title displayed on the native window titlebar. |
| `width` | `number` | `1024` | Initial window width in logical screen pixels. |
| `height` | `number` | `768` | Initial window height in logical screen pixels. |
| `minWidth` | `number` | `300` | Minimum allowed window width when resized by the user. |
| `minHeight` | `number` | `200` | Minimum allowed window height when resized by the user. |
| `resizable` | `boolean` | `true` | Whether the window can be resized by the user. |
| `frameless` | `boolean` | `false` | When true, removes the OS title bar and borders for custom header designs. |
| `devTools` | `boolean` | `true` | Enables F12 DevTools inspection during development. |
| `devUrl` | `string` | `"http://localhost:5173"` | Development server URL monitored by `quantra dev`. |
| `distPath` | `string` | `"dist"` | Directory containing the compiled frontend production assets. |
| `customSchemeHost` | `string` | `"app.localhost"` | Virtual domain mapped to the `distPath` folder (`https://app.localhost/`). |
