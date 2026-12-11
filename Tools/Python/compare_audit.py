"""Compara duas auditorias de golpes (Saved/StrikeAudit.json) e escreve o resumo em Markdown.

Uso: python -I compare_audit.py <anterior.json|-> <atual.json> <saida.md>
Codigo de saida 1 se algum golpe piorou (nota menor ou criterio que passava e agora falha).
"""
import json
import sys


def load(p):
    if p == "-":
        return {}
    try:
        return {(r["estilo"], r["golpe"]): r for r in json.load(open(p, encoding="utf-8"))}
    except FileNotFoundError:
        return {}


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    old, new, out = load(sys.argv[1]), load(sys.argv[2]), sys.argv[3]
    lines = ["| Estilo | Golpe | Montagem | Nota | Antes | Falhas |", "|---|---|---|---|---|---|"]
    worse = []
    for key, r in new.items():
        o = old.get(key)
        before = f"{o['nota']}/{o['total']}" if o else "—"
        fails = [c["criterio"] + " (" + c["medido"] + ")" for c in r["checks"] if not c["ok"]]
        mark = ""
        if o:
            was_ok = {c["criterio"] for c in o["checks"] if c["ok"]}
            lost = [c["criterio"] for c in r["checks"] if not c["ok"] and c["criterio"] in was_ok]
            if r["nota"] < o["nota"] or lost:
                worse.append(f"{key[0]} {key[1]}: " + ", ".join(lost or ["nota menor"]))
                mark = " ⚠️"
            elif r["nota"] > o["nota"]:
                mark = " ⬆️"
        lines.append(f"| {key[0]} | {key[1]} | `{r['montagem']}` | {r['nota']}/{r['total']}{mark} | {before} | {'; '.join(fails) or '—'} |")
    total = sum(r["nota"] for r in new.values()), sum(r["total"] for r in new.values())
    head = [f"Auditoria: **{total[0]}/{total[1]}** criterios em {len(new)} golpes.", ""]
    if worse:
        head += ["**Pioraram:**", *[f"- {w}" for w in worse], ""]
    open(out, "w", encoding="utf-8").write("\n".join(head + lines) + "\n")
    print("\n".join(head + lines))
    sys.exit(1 if worse else 0)


if __name__ == "__main__":
    main()
