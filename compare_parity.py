# -*- coding: utf-8 -*-
"""
Comparador independiente de equivalencia cruzada C++98 / Python (Etapa 11).
Ejecuta ambos programas con --parity-dump y verifica:
- Resultado de cada operacion (success, final_rot, cantidad y orden de pasos)
- Trazas completas por campos semanticos comunes (rotation_type, unbalanced_node_id, snapshots)
- Estado estructural final, propiedades de nodos y persistencia con nodo inactivo (id=25)
Cumple RC-04 (Programacion Estructurada Estricta).
"""

import os
import subprocess
import sys


def parse_kv_tokens(tokens):
    out = {}
    for tok in tokens:
        if "=" in tok:
            parts = tok.split("=", 1)
            out[parts[0]] = parts[1]
    return out


def parse_parity_dump(raw_text):
    parsed = {
        "ops": {},
        "next_id": "",
        "stats": "",
        "pre": "",
        "in": "",
        "post": "",
        "nodes": [],
    }
    lines = raw_text.splitlines()
    for line in lines:
        stripped = line.strip()
        if stripped != "":
            tokens = stripped.split()
            tag = tokens[0]
            if tag == "OP" and len(tokens) >= 2:
                op_id = int(tokens[1])
                kv = parse_kv_tokens(tokens[2:])
                parsed["ops"][op_id] = {
                    "success": kv.get("success", ""),
                    "final_rot": kv.get("final_rot", ""),
                    "steps_count": kv.get("steps", ""),
                    "steps": {},
                }
            elif tag == "STEP" and len(tokens) >= 3:
                op_id = int(tokens[1])
                st_idx = int(tokens[2])
                kv = parse_kv_tokens(tokens[3:])
                if op_id in parsed["ops"]:
                    parsed["ops"][op_id]["steps"][st_idx] = {
                        "rot": kv.get("rot", ""),
                        "unbal": kv.get("unbal", ""),
                        "nodes_count": kv.get("nodes", ""),
                        "nodes": [],
                    }
            elif tag == "SNODE" and len(tokens) >= 3:
                op_id = int(tokens[1])
                st_idx = int(tokens[2])
                kv = parse_kv_tokens(tokens[3:])
                if op_id in parsed["ops"] and st_idx in parsed["ops"][op_id]["steps"]:
                    parsed["ops"][op_id]["steps"][st_idx]["nodes"].append(kv)
            elif tag == "NEXT_ID" and len(tokens) >= 2:
                parsed["next_id"] = tokens[1]
            elif tag == "STATS":
                parsed["stats"] = " ".join(tokens[1:])
            elif tag == "PRE" and len(tokens) >= 2:
                parsed["pre"] = tokens[1]
            elif tag == "IN" and len(tokens) >= 2:
                parsed["in"] = tokens[1]
            elif tag == "POST" and len(tokens) >= 2:
                parsed["post"] = tokens[1]
            elif tag == "NODE":
                parsed["nodes"].append(parse_kv_tokens(tokens[1:]))
    return parsed


def compare_dumps(cpp_data, py_data):
    diff_found = False
    diff_report = ""

    op_keys = sorted(set(list(cpp_data["ops"].keys()) + list(py_data["ops"].keys())))
    idx_k = 0
    while idx_k < len(op_keys) and not diff_found:
        op_id = op_keys[idx_k]
        if op_id not in cpp_data["ops"] or op_id not in py_data["ops"]:
            diff_found = True
            diff_report = (
                "Operacion "
                + str(op_id)
                + " | campo=presencia | C++="
                + str(op_id in cpp_data["ops"])
                + " | Python="
                + str(op_id in py_data["ops"])
            )
        else:
            c_op = cpp_data["ops"][op_id]
            p_op = py_data["ops"][op_id]
            if c_op["success"] != p_op["success"]:
                diff_found = True
                diff_report = (
                    "Operacion "
                    + str(op_id)
                    + " | campo=success | C++="
                    + c_op["success"]
                    + " | Python="
                    + p_op["success"]
                )
            elif c_op["final_rot"] != p_op["final_rot"]:
                diff_found = True
                diff_report = (
                    "Operacion "
                    + str(op_id)
                    + " | campo=final_rotation | C++="
                    + c_op["final_rot"]
                    + " | Python="
                    + p_op["final_rot"]
                )
            elif c_op["steps_count"] != p_op["steps_count"]:
                diff_found = True
                diff_report = (
                    "Operacion "
                    + str(op_id)
                    + " | campo=steps_count | C++="
                    + c_op["steps_count"]
                    + " | Python="
                    + p_op["steps_count"]
                )
            else:
                st_keys = sorted(set(list(c_op["steps"].keys()) + list(p_op["steps"].keys())))
                idx_s = 0
                while idx_s < len(st_keys) and not diff_found:
                    st_id = st_keys[idx_s]
                    if st_id not in c_op["steps"] or st_id not in p_op["steps"]:
                        diff_found = True
                        diff_report = (
                            "Operacion "
                            + str(op_id)
                            + " paso "
                            + str(st_id)
                            + " | campo=presencia | C++="
                            + str(st_id in c_op["steps"])
                            + " | Python="
                            + str(st_id in p_op["steps"])
                        )
                    else:
                        c_st = c_op["steps"][st_id]
                        p_st = p_op["steps"][st_id]
                        if c_st["rot"] != p_st["rot"]:
                            diff_found = True
                            diff_report = (
                                "Operacion "
                                + str(op_id)
                                + " paso "
                                + str(st_id)
                                + " | campo=rotation_type | C++="
                                + c_st["rot"]
                                + " | Python="
                                + p_st["rot"]
                            )
                        elif c_st["unbal"] != p_st["unbal"]:
                            diff_found = True
                            diff_report = (
                                "Operacion "
                                + str(op_id)
                                + " paso "
                                + str(st_id)
                                + " | campo=unbalanced_node_id | C++="
                                + c_st["unbal"]
                                + " | Python="
                                + p_st["unbal"]
                            )
                        elif len(c_st["nodes"]) != len(p_st["nodes"]):
                            diff_found = True
                            diff_report = (
                                "Operacion "
                                + str(op_id)
                                + " paso "
                                + str(st_id)
                                + " | campo=snapshot_nodes_len | C++="
                                + str(len(c_st["nodes"]))
                                + " | Python="
                                + str(len(p_st["nodes"]))
                            )
                        else:
                            idx_n = 0
                            while idx_n < len(c_st["nodes"]) and not diff_found:
                                cn = c_st["nodes"][idx_n]
                                pn = p_st["nodes"][idx_n]
                                if cn != pn:
                                    diff_found = True
                                    diff_report = (
                                        "Operacion "
                                        + str(op_id)
                                        + " paso "
                                        + str(st_id)
                                        + " nodo_idx="
                                        + str(idx_n)
                                        + " | campo=snapshot_node | C++="
                                        + str(cn)
                                        + " | Python="
                                        + str(pn)
                                    )
                                idx_n = idx_n + 1
                    idx_s = idx_s + 1
        idx_k = idx_k + 1

    if not diff_found:
        for scalar_field in ["next_id", "stats", "pre", "in", "post"]:
            if not diff_found and cpp_data[scalar_field] != py_data[scalar_field]:
                diff_found = True
                diff_report = (
                    "Estado final | campo="
                    + scalar_field
                    + " | C++="
                    + cpp_data[scalar_field]
                    + " | Python="
                    + py_data[scalar_field]
                )

    if not diff_found:
        if len(cpp_data["nodes"]) != len(py_data["nodes"]):
            diff_found = True
            diff_report = (
                "Estado final | campo=nodes_len | C++="
                + str(len(cpp_data["nodes"]))
                + " | Python="
                + str(len(py_data["nodes"]))
            )
        else:
            idx_fn = 0
            has_inactive = False
            while idx_fn < len(cpp_data["nodes"]) and not diff_found:
                cn = cpp_data["nodes"][idx_fn]
                pn = py_data["nodes"][idx_fn]
                if cn != pn:
                    diff_found = True
                    diff_report = (
                        "Estado final nodo_idx="
                        + str(idx_fn)
                        + " | campo=node | C++="
                        + str(cn)
                        + " | Python="
                        + str(pn)
                    )
                if cn.get("active") == "0":
                    has_inactive = True
                idx_fn = idx_fn + 1

            if not diff_found and not has_inactive:
                diff_found = True
                diff_report = "Estado final | campo=inactive_node | C++/Python=Ningun nodo inactivo tras persistencia"

    return (not diff_found), diff_report


def main():
    root_dir = os.path.dirname(os.path.abspath(__file__))
    cpp_exe = os.path.join(root_dir, "Aplicativo en C++", "DLDD-MAFF-JDLA.exe")
    py_script = os.path.join(root_dir, "Aplicativo en Python", "DLDD-MAFF-JDLA.py")

    cpp_res = subprocess.run([cpp_exe, "--parity-dump"], capture_output=True, text=True)
    py_res = subprocess.run([sys.executable, py_script, "--parity-dump"], capture_output=True, text=True)

    exit_code = 1
    if cpp_res.returncode != 0:
        print("[ERROR] C++ --parity-dump fallo:", cpp_res.stderr)
    elif py_res.returncode != 0:
        print("[ERROR] Python --parity-dump fallo:", py_res.stderr)
    else:
        cpp_data = parse_parity_dump(cpp_res.stdout)
        py_data = parse_parity_dump(py_res.stdout)
        ok, diff_msg = compare_dumps(cpp_data, py_data)
        if ok:
            print(
                "[OK] Equivalencia completa C++98 / Python verificada ("
                + str(len(cpp_data["ops"]))
                + " operaciones, trazas completas, final_rotation, instantaneas y persistencia con nodo inactivo)."
            )
            exit_code = 0
        else:
            print("[DIFF] Primera diferencia detectada:")
            print(diff_msg)
            exit_code = 1
    return exit_code


if __name__ == "__main__":
    sys.exit(main())
