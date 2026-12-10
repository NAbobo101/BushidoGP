# ADR 0001 — Versão da engine e toolchain

- **Data:** 10/12/2026
- **Status:** Aceito

## Contexto
O GDD pede "UE 5.6+". Em dez/2026 a 5.8.x é a última estável; a 5.9 existe só como preview (MegaJam, nov/2026) com partes em protótipo.

## Decisão
- **Unreal Engine 5.8.x** (instalada pelo Epic Launcher em `C:\Program Files\Epic Games\UE_5.8`).
- **Visual Studio 2026 Community** como IDE; **MSVC 14.50** como toolset (recomendado pela Epic para a 5.8). As Build Tools 2026 (18.5) já têm o 14.50.35717.
- Windows SDK 10.0.26100.
- Não usar MSVC 14.51+ até a Epic validar (relatos de falha de compilação).

## Consequências
- Ganhamos o **Unreal MCP oficial** (experimental) e os toolsets de automação do editor.
- Migração para a 5.9 só depois do lançamento final e de um ADR próprio.
