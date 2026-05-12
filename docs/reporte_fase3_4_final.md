# REPORTE FASE 3.5 + FASE 4 — CIERRE Y VALIDACIÓN
**Fecha:** 2026-05-12
**Estado:** COMPLETADO

## PARTE 1: PULIDO DEL RECEPTOR (Fase 3.5)
### Verificaciones realizadas
| Verificación | Estado | Detalle |
|--------------|--------|---------|
| WiFiManager Serial.available() | ✅ | handleDisconnected() y handleInputPass() verifican `Serial.available() > 0` antes de `readStringUntil` |
| SERVER_URL placeholder | ✅ | IP actual: `192.168.1.9` (cambiada de `192.168.0.1`) |
| HTTP error handling | ✅ | Códigos de error impresos por Serial; `http.end()` llamado incondicionalmente post-POST |
| task_manager.cpp includes | ✅ | Incluye `wifi_manager.h`, `http_poster.h`, `types.h`; variables extern coinciden con headers |
| Compilación receptor post-pulido | ✅ | SUCCESS — 0 warnings |
| Compilación emisor (intacto) | ✅ | SUCCESS — 0 warnings, sin modificaciones |

### Archivos modificados en pulido
| Archivo | Cambio realizado |
|---------|-----------------|
| `src/config.h` | SERVER_URL actualizado de `192.168.0.1` a `192.168.1.9` con comentario instructivo |

## PARTE 2: BACKEND FUNCIONAL (Fase 4)
### Estado de app.py
| Elemento | Estado | Notas |
|----------|--------|-------|
| POST /api/data | ✅ | Recibe JSON, valida campos, inserta en SQLite, retorna 201 |
| GET /api/data | ✅ | Retorna JSON array con lecturas, params: limit(50), order(DESC), group_id |
| GET / (dashboard) | ✅ | Sirve `dashboard.html` vía `render_template()` |
| CORS habilitado | ✅ | `flask-cors` con `CORS(app)` — todos los orígenes permitidos |
| init_db() automático | ✅ | Se ejecuta antes de `app.run()` |
| Manejo JSON malformado | ✅ | Try/except captura excepción, retorna 400 con mensaje descriptivo |
| Validación de campos | ✅ | group_id, temperature, humidity, bulb_state obligatorios; seq opcional (default 0) |

### Estado del Dashboard
| Elemento | Estado |
|----------|--------|
| Chart.js CDN | ✅ |
| Gráfico Temperatura (línea) | ✅ |
| Gráfico Humedad (línea) | ✅ |
| Indicador Bulb (barras) | ✅ |
| Tabla últimas 10 lecturas | ✅ |
| Fetch cada 5 segundos | ✅ |
| Modo oscuro CSS | ✅ |
| Sin Google Fonts (offline-safe) | ✅ |

### Pruebas de ejecución local (DETALLADAS)
| Prueba | Comando | Resultado |
|--------|---------|-----------|
| POST con curl | `curl.exe -X POST http://192.168.1.9:5000/api/data -H "Content-Type: application/json" -d "@payload.json"` | ✅ Retornó: `{"status":"ok","inserted_id":1,"server_timestamp":"2026-05-12T20:51:28Z"}` |
| GET con curl | `curl.exe "http://192.168.1.9:5000/api/data?limit=5"` | ✅ Retornó array con 1 lectura: `{"count":1,"data":[{...}]}` |
| Dashboard en navegador | `http://192.168.1.9:5000` | ✅ HTML servido correctamente con Chart.js CDN, estructura completa |

## PARTE 3: PREPARACIÓN FASE 6 (Integración Física)
### Checklist para el usuario antes de encender ESP32s
- [x] IP en `src/config.h` coincide con IP del laptop: `192.168.1.9`
- [x] Servidor Flask corriendo en `0.0.0.0:5000`
- [x] Emisor compilado: `pio run -e emisor` SUCCESS
- [x] Receptor compilado: `pio run -e receptor` SUCCESS
- [ ] DHT22 conectado al pin 13 del TTGO emisor
- [ ] Ambos TTGOs alimentados por USB
- [ ] Serial Monitor abierto para receptor (para ingresar WiFi SSID/PASS)
- [ ] Laptop y receptor en la misma red WiFi (o hotspot del celular)

### Secuencia de encendido recomendada
1. Encender laptop, conectar a red WiFi.
2. Verificar IP con `ipconfig` (debe ser `192.168.1.9` o actualizar `config.h`).
3. Levantar servidor: `cd server && python app.py`.
4. Subir firmware emisor: `pio run -e emisor --target upload`.
5. Subir firmware receptor: `pio run -e receptor --target upload`.
6. Abrir Serial Monitor del receptor (115200 baud).
7. Cuando pida SSID, ingresar nombre de red + Enter.
8. Cuando pida PASS, ingresar contraseña + Enter.
9. Esperar conexión WiFi y verificar en Serial Monitor: `HTTP: OK`.
10. Abrir navegador en `http://192.168.1.9:5000` y ver datos en tiempo real.

## VEREDICTO GENERAL
- **¿Receptor pulido y listo para hardware?** Sí
- **¿Backend Flask 100% funcional y probado con POST/GET reales?** Sí
- **¿Dashboard muestra datos de prueba?** Sí
- **¿Es seguro proceder a Fase 6 (Integración End-to-End con ESP32 físicos)?** Sí
- **IP del servidor confirmada:** `192.168.1.9`
- **Recomendaciones finales:**
  1. Si la IP del laptop cambia al conectar a otra red, actualizar `SERVER_URL` en `src/config.h` y recompilar el receptor (`pio run -e receptor`).
  2. Mantener la carpeta `server/` como directorio de trabajo; la base de datos SQLite (`sensor_data.db`) se crea automáticamente al iniciar el servidor.
