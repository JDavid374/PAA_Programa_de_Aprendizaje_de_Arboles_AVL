# -*- coding: utf-8 -*-
"""
Programa de Aprendizaje de Arboles AVL (PAA) - Version Python
Etapa 8: Nucleo AVL, trazas inmutables y persistencia estructural .json.
Cumple estrictamente RC-04 (Programacion Estructurada Estricta):
Sin break, continue, match/case, expresiones condicionales en linea ni return en funciones void.
"""

import ctypes
from dataclasses import dataclass
import json
import math
import os
import sys
import tempfile
import tkinter as tk
from tkinter import filedialog, messagebox
import customtkinter as ctk
import darkdetect


# ============================================================================
# CAPA 1: TIPOS, CONSTANTES Y MODELO DE TRAZAS INMUTABLES
# ============================================================================

class RotationType:
    NONE = "NONE"
    LL = "LL"
    RR = "RR"
    LR = "LR"
    RL = "RL"


class NodeHighlight:
    NONE = "NONE"
    VISIT = "VISIT"
    TARGET = "TARGET"
    UNBALANCED = "UNBALANCED"
    PIVOT = "PIVOT"
    MODIFIED = "MODIFIED"
    DELETED = "DELETED"
    INACTIVE = "INACTIVE"
    BLOCKED = "BLOCKED"


@dataclass(frozen=True)
class SnapshotNode:
    id: int
    value: float
    height: int
    balance_factor: int
    active: bool
    effectively_blocked: bool
    parent_id: int
    left_id: int
    right_id: int
    highlight: str


@dataclass(frozen=True)
class OperationStep:
    step_index: int
    action_title: str
    explanation: str
    rotation_type: str
    unbalanced_node_id: int
    nodes: tuple


class TreeStats:
    def __init__(
        self,
        total_nodes=0,
        active_nodes=0,
        inactive_nodes=0,
        height=0,
        is_balanced=True,
    ):
        self.total_nodes = total_nodes
        self.active_nodes = active_nodes
        self.inactive_nodes = inactive_nodes
        self.height = height
        self.is_balanced = is_balanced


class OperationReport:
    def __init__(self, operation_name=""):
        self.success = False
        self.operation_name = operation_name
        self.message = ""
        self.final_rotation = RotationType.NONE
        self.steps = []
        self.final_stats = TreeStats()


class NodeQueryResult:
    def __init__(self):
        self.found = False
        self.node_id = -1
        self.value = 0.0
        self.height = 0
        self.balance_factor = 0
        self.depth = 0
        self.active = True
        self.blocked_by_ancestor = False
        self.effectively_blocked = False
        self.has_parent = False
        self.parent_value = 0.0
        self.has_left = False
        self.left_value = 0.0
        self.has_right = False
        self.right_value = 0.0


# ============================================================================
# UTILIDADES NUMERICAS IEEE-754 Y FORMATO
# ============================================================================

def is_finite_float(val):
    result = False
    if not isinstance(val, bool) and isinstance(val, (int, float)):
        try:
            result = math.isfinite(float(val))
        except OverflowError:
            result = False
    return result


def normalize_double(val):
    fval = float(val)
    if fval == 0.0:
        fval = 0.0
    return fval


def parse_numeric_input(text):
    ok = False
    out_val = 0.0
    err_msg = ""

    if not isinstance(text, str):
        err_msg = "Entrada invalida: se esperaba texto numerico."
    else:
        cleaned = text.strip()
        if len(cleaned) == 0:
            err_msg = "Entrada vacia: ingrese un numero valido."
        else:
            lower_cleaned = cleaned.lower()
            if (
                lower_cleaned == "nan"
                or lower_cleaned == "+nan"
                or lower_cleaned == "-nan"
                or lower_cleaned == "inf"
                or lower_cleaned == "+inf"
                or lower_cleaned == "-inf"
                or lower_cleaned == "infinity"
                or lower_cleaned == "+infinity"
                or lower_cleaned == "-infinity"
            ):
                err_msg = "Valor no permitido: ingrese un numero valido."
            else:
                try:
                    parsed = float(cleaned)
                    if not math.isfinite(parsed):
                        err_msg = "El numero ingresado esta fuera del rango permitido."
                    else:
                        out_val = normalize_double(parsed)
                        ok = True
                except ValueError:
                    err_msg = "Formato numerico invalido: '" + cleaned + "'."

    return ok, out_val, err_msg


def format_for_storage(val):
    norm = normalize_double(val)
    return repr(norm)


def format_for_display(val, max_len=0):
    norm = normalize_double(val)
    if norm.is_integer() and abs(norm) < 1e15:
        text = str(int(norm))
    else:
        text = format(norm, ".15g")
        if text == "-0":
            text = "0"

    if max_len > 0 and len(text) > max_len:
        if max_len <= 3:
            text = text[:max_len]
        else:
            text = text[: max_len - 3] + "..."

    return text


# ============================================================================
# CAPA 2: DOMINIO AVL (AVLNode, AVLTree)
# ============================================================================

class AVLNode:
    def __init__(self, node_id, value):
        self.id = node_id
        self.value = normalize_double(value)
        self.left = None
        self.right = None
        self.parent = None
        self.height = 1
        self.balance_factor = 0
        self.active = True


class AVLTree:
    def __init__(self):
        self._root = None
        self._next_node_id = 1

    def clear(self):
        self._root = None
        self._next_node_id = 1

    def is_empty(self):
        return self._root is None

    def get_root(self):
        return self._root

    def get_next_node_id(self):
        return self._next_node_id

    def _get_height(self, node):
        h = 0
        if node is not None:
            h = node.height
        return h

    def _update_node_metrics(self, node):
        if node is not None:
            lh = self._get_height(node.left)
            rh = self._get_height(node.right)
            if lh >= rh:
                node.height = 1 + lh
            else:
                node.height = 1 + rh
            node.balance_factor = lh - rh

    def is_blocked_by_ancestor(self, node):
        blocked = False
        if node is not None:
            curr = node.parent
            while curr is not None and not blocked:
                if not curr.active:
                    blocked = True
                curr = curr.parent
        return blocked

    def is_effectively_blocked(self, node):
        blocked = False
        if node is not None:
            if not node.active:
                blocked = True
            else:
                blocked = self.is_blocked_by_ancestor(node)
        return blocked

    def _find_node(self, value):
        target = normalize_double(value)
        curr = self._root
        found_node = None
        done = False
        while curr is not None and not done:
            if target == curr.value:
                found_node = curr
                done = True
            elif target < curr.value:
                curr = curr.left
            else:
                curr = curr.right
        return found_node

    def _collect_stats(self, node, acc):
        if node is not None:
            acc["total"] = acc["total"] + 1
            if node.active:
                acc["active"] = acc["active"] + 1
            else:
                acc["inactive"] = acc["inactive"] + 1
            if abs(node.balance_factor) > 1:
                acc["balanced"] = False
            self._collect_stats(node.left, acc)
            self._collect_stats(node.right, acc)

    def get_stats(self):
        acc = {"total": 0, "active": 0, "inactive": 0, "balanced": True}
        self._collect_stats(self._root, acc)
        return TreeStats(
            total_nodes=acc["total"],
            active_nodes=acc["active"],
            inactive_nodes=acc["inactive"],
            height=self._get_height(self._root),
            is_balanced=acc["balanced"],
        )

    def _preorder_rec(self, node, out_list):
        if node is not None:
            out_list.append(node.value)
            self._preorder_rec(node.left, out_list)
            self._preorder_rec(node.right, out_list)

    def _inorder_rec(self, node, out_list):
        if node is not None:
            self._inorder_rec(node.left, out_list)
            out_list.append(node.value)
            self._inorder_rec(node.right, out_list)

    def _postorder_rec(self, node, out_list):
        if node is not None:
            self._postorder_rec(node.left, out_list)
            self._postorder_rec(node.right, out_list)
            out_list.append(node.value)

    def preorder(self):
        out_list = []
        self._preorder_rec(self._root, out_list)
        return out_list

    def inorder(self):
        out_list = []
        self._inorder_rec(self._root, out_list)
        return out_list

    def postorder(self):
        out_list = []
        self._postorder_rec(self._root, out_list)
        return out_list

    def _capture_rec(self, node, highlights, out_nodes):
        if node is not None:
            hl = NodeHighlight.NONE
            if node.id in highlights:
                hl = highlights[node.id]
            elif not node.active:
                hl = NodeHighlight.INACTIVE
            elif self.is_blocked_by_ancestor(node):
                hl = NodeHighlight.BLOCKED

            parent_id = -1
            if node.parent is not None:
                parent_id = node.parent.id
            left_id = -1
            if node.left is not None:
                left_id = node.left.id
            right_id = -1
            if node.right is not None:
                right_id = node.right.id

            snap = SnapshotNode(
                id=node.id,
                value=node.value,
                height=node.height,
                balance_factor=node.balance_factor,
                active=node.active,
                effectively_blocked=self.is_effectively_blocked(node),
                parent_id=parent_id,
                left_id=left_id,
                right_id=right_id,
                highlight=hl,
            )
            out_nodes.append(snap)
            self._capture_rec(node.left, highlights, out_nodes)
            self._capture_rec(node.right, highlights, out_nodes)

    def capture_snapshot(self, highlights=None):
        hl_map = {}
        if highlights is not None:
            hl_map = highlights
        out_nodes = []
        self._capture_rec(self._root, hl_map, out_nodes)
        return tuple(out_nodes)

    def _add_step(
        self,
        report,
        title,
        explanation,
        rotation_type=RotationType.NONE,
        unbalanced_id=-1,
        highlights=None,
    ):
        step = OperationStep(
            step_index=len(report.steps) + 1,
            action_title=title,
            explanation=explanation,
            rotation_type=rotation_type,
            unbalanced_node_id=unbalanced_id,
            nodes=self.capture_snapshot(highlights),
        )
        report.steps.append(step)

    def _rotate_right(self, y):
        x = y.left
        t2 = x.right
        parent = y.parent

        x.right = y
        y.parent = x
        y.left = t2
        if t2 is not None:
            t2.parent = y

        x.parent = parent
        if parent is None:
            self._root = x
        elif parent.left is y:
            parent.left = x
        else:
            parent.right = x

        self._update_node_metrics(y)
        self._update_node_metrics(x)
        return x

    def _rotate_left(self, x):
        y = x.right
        t2 = y.left
        parent = x.parent

        y.left = x
        x.parent = y
        x.right = t2
        if t2 is not None:
            t2.parent = x

        y.parent = parent
        if parent is None:
            self._root = y
        elif parent.left is x:
            parent.left = y
        else:
            parent.right = y

        self._update_node_metrics(x)
        self._update_node_metrics(y)
        return y

    def _rebalance_upward(self, start_node, report):
        curr = start_node
        while curr is not None:
            self._update_node_metrics(curr)
            bf = curr.balance_factor

            if bf > 1:
                left_child = curr.left
                left_bf = 0
                if left_child is not None:
                    left_bf = left_child.balance_factor

                if left_bf >= 0:
                    hl_before = {
                        curr.id: NodeHighlight.UNBALANCED,
                        left_child.id: NodeHighlight.PIVOT,
                    }
                    self._add_step(
                        report,
                        "Desequilibrio LL detectado",
                        "Nodo "
                        + format_for_display(curr.value)
                        + " tiene FE="
                        + str(bf)
                        + " (sobrecarga izquierda). Se aplicara rotacion simple derecha (LL).",
                        RotationType.LL,
                        curr.id,
                        hl_before,
                    )
                    new_sub = self._rotate_right(curr)
                    report.final_rotation = RotationType.LL
                    hl_after = {new_sub.id: NodeHighlight.PIVOT}
                    self._add_step(
                        report,
                        "Rotacion LL completada",
                        "Rotacion simple derecha aplicada. Nueva raiz del subarbol: "
                        + format_for_display(new_sub.value)
                        + ".",
                        RotationType.LL,
                        -1,
                        hl_after,
                    )
                    curr = new_sub.parent
                else:
                    pivot = left_child.right
                    hl_before = {
                        curr.id: NodeHighlight.UNBALANCED,
                        left_child.id: NodeHighlight.PIVOT,
                        pivot.id: NodeHighlight.TARGET,
                    }
                    self._add_step(
                        report,
                        "Desequilibrio LR detectado",
                        "Nodo "
                        + format_for_display(curr.value)
                        + " tiene FE="
                        + str(bf)
                        + " y su hijo izquierdo FE="
                        + str(left_bf)
                        + ". Se aplicara rotacion doble izquierda-derecha (LR).",
                        RotationType.LR,
                        curr.id,
                        hl_before,
                    )
                    mid_sub = self._rotate_left(left_child)
                    self._add_step(
                        report,
                        "Rotacion LR - Paso 1 (Izquierda)",
                        "Rotacion simple izquierda en hijo izquierdo completada. Pivote intermedio: "
                        + format_for_display(mid_sub.value)
                        + ".",
                        RotationType.LR,
                        curr.id,
                        {curr.id: NodeHighlight.UNBALANCED, mid_sub.id: NodeHighlight.PIVOT},
                    )
                    new_sub = self._rotate_right(curr)
                    report.final_rotation = RotationType.LR
                    self._add_step(
                        report,
                        "Rotacion LR completada",
                        "Rotacion simple derecha completada. Nueva raiz del subarbol: "
                        + format_for_display(new_sub.value)
                        + ".",
                        RotationType.LR,
                        -1,
                        {new_sub.id: NodeHighlight.PIVOT},
                    )
                    curr = new_sub.parent

            elif bf < -1:
                right_child = curr.right
                right_bf = 0
                if right_child is not None:
                    right_bf = right_child.balance_factor

                if right_bf <= 0:
                    hl_before = {
                        curr.id: NodeHighlight.UNBALANCED,
                        right_child.id: NodeHighlight.PIVOT,
                    }
                    self._add_step(
                        report,
                        "Desequilibrio RR detectado",
                        "Nodo "
                        + format_for_display(curr.value)
                        + " tiene FE="
                        + str(bf)
                        + " (sobrecarga derecha). Se aplicara rotacion simple izquierda (RR).",
                        RotationType.RR,
                        curr.id,
                        hl_before,
                    )
                    new_sub = self._rotate_left(curr)
                    report.final_rotation = RotationType.RR
                    self._add_step(
                        report,
                        "Rotacion RR completada",
                        "Rotacion simple izquierda aplicada. Nueva raiz del subarbol: "
                        + format_for_display(new_sub.value)
                        + ".",
                        RotationType.RR,
                        -1,
                        {new_sub.id: NodeHighlight.PIVOT},
                    )
                    curr = new_sub.parent
                else:
                    pivot = right_child.left
                    hl_before = {
                        curr.id: NodeHighlight.UNBALANCED,
                        right_child.id: NodeHighlight.PIVOT,
                        pivot.id: NodeHighlight.TARGET,
                    }
                    self._add_step(
                        report,
                        "Desequilibrio RL detectado",
                        "Nodo "
                        + format_for_display(curr.value)
                        + " tiene FE="
                        + str(bf)
                        + " y su hijo derecho FE="
                        + str(right_bf)
                        + ". Se aplicara rotacion doble derecha-izquierda (RL).",
                        RotationType.RL,
                        curr.id,
                        hl_before,
                    )
                    mid_sub = self._rotate_right(right_child)
                    self._add_step(
                        report,
                        "Rotacion RL - Paso 1 (Derecha)",
                        "Rotacion simple derecha en hijo derecho completada. Pivote intermedio: "
                        + format_for_display(mid_sub.value)
                        + ".",
                        RotationType.RL,
                        curr.id,
                        {curr.id: NodeHighlight.UNBALANCED, mid_sub.id: NodeHighlight.PIVOT},
                    )
                    new_sub = self._rotate_left(curr)
                    report.final_rotation = RotationType.RL
                    self._add_step(
                        report,
                        "Rotacion RL completada",
                        "Rotacion simple izquierda completada. Nueva raiz del subarbol: "
                        + format_for_display(new_sub.value)
                        + ".",
                        RotationType.RL,
                        -1,
                        {new_sub.id: NodeHighlight.PIVOT},
                    )
                    curr = new_sub.parent
            else:
                curr = curr.parent

    def insert(self, value):
        report = OperationReport("INSERTAR")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: ingrese un numero valido."
            report.final_stats = self.get_stats()
        else:
            val = normalize_double(value)
            if self._root is None:
                new_node = AVLNode(self._next_node_id, val)
                self._next_node_id = self._next_node_id + 1
                self._root = new_node
                self._add_step(
                    report,
                    "Insercion en raiz",
                    "Se inserto "
                    + format_for_display(val)
                    + " como raiz del arbol AVL.",
                    RotationType.NONE,
                    -1,
                    {new_node.id: NodeHighlight.TARGET},
                )
                report.success = True
                report.message = "Valor " + format_for_display(val) + " insertado correctamente."
                report.final_stats = self.get_stats()
            else:
                self._add_step(
                    report,
                    "Estado inicial",
                    "Iniciando insercion del valor " + format_for_display(val) + ".",
                    RotationType.NONE,
                    -1,
                    {},
                )
                curr = self._root
                parent = None
                duplicate_node = None
                blocked_ancestor = None
                done = False

                while curr is not None and not done:
                    if val == curr.value:
                        duplicate_node = curr
                        done = True
                    else:
                        if not curr.active and blocked_ancestor is None:
                            blocked_ancestor = curr
                        self._add_step(
                            report,
                            "Recorrido de insercion",
                            "Comparando "
                            + format_for_display(val)
                            + " con nodo "
                            + format_for_display(curr.value)
                            + ".",
                            RotationType.NONE,
                            -1,
                            {curr.id: NodeHighlight.VISIT},
                        )
                        parent = curr
                        if val < curr.value:
                            curr = curr.left
                        else:
                            curr = curr.right

                if duplicate_node is not None:
                    report.success = False
                    if duplicate_node.active:
                        report.message = (
                            "Valor duplicado rechazado: "
                            + format_for_display(val)
                            + " ya existe en el arbol."
                        )
                    else:
                        report.message = (
                            "Valor duplicado rechazado: "
                            + format_for_display(val)
                            + " ya existe en el arbol (en estado desactivado)."
                        )
                    self._add_step(
                        report,
                        "Insercion rechazada (duplicado)",
                        report.message,
                        RotationType.NONE,
                        -1,
                        {duplicate_node.id: NodeHighlight.UNBALANCED},
                    )
                    report.final_stats = self.get_stats()
                elif blocked_ancestor is not None:
                    report.success = False
                    report.message = (
                        "Insercion bloqueada: la rama desciende bajo el nodo desactivado "
                        + format_for_display(blocked_ancestor.value)
                        + "."
                    )
                    self._add_step(
                        report,
                        "Insercion rechazada (rama bloqueada)",
                        report.message,
                        RotationType.NONE,
                        -1,
                        {blocked_ancestor.id: NodeHighlight.BLOCKED},
                    )
                    report.final_stats = self.get_stats()
                else:
                    new_node = AVLNode(self._next_node_id, val)
                    self._next_node_id = self._next_node_id + 1
                    new_node.parent = parent
                    if val < parent.value:
                        parent.left = new_node
                    else:
                        parent.right = new_node

                    self._add_step(
                        report,
                        "Nodo enlazado",
                        "Se enlazo "
                        + format_for_display(val)
                        + " como hijo de "
                        + format_for_display(parent.value)
                        + ". Verificando equilibrio AVL.",
                        RotationType.NONE,
                        -1,
                        {new_node.id: NodeHighlight.TARGET},
                    )
                    self._rebalance_upward(parent, report)
                    self._add_step(
                        report,
                        "Insercion finalizada",
                        "Arbol AVL equilibrado tras insertar "
                        + format_for_display(val)
                        + ".",
                        report.final_rotation,
                        -1,
                        {new_node.id: NodeHighlight.TARGET},
                    )
                    report.success = True
                    report.message = (
                        "Valor " + format_for_display(val) + " insertado correctamente."
                    )
                    report.final_stats = self.get_stats()

        return report

    def search(self, value):
        report = OperationReport("BUSCAR")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: ingrese un numero valido."
            report.final_stats = self.get_stats()
        elif self._root is None:
            report.success = False
            report.message = "El arbol esta vacio."
            report.final_stats = self.get_stats()
        else:
            val = normalize_double(value)
            self._add_step(
                report,
                "Estado inicial",
                "Iniciando busqueda del valor " + format_for_display(val) + ".",
                RotationType.NONE,
                -1,
                {},
            )
            curr = self._root
            found_node = None
            done = False

            while curr is not None and not done:
                if val == curr.value:
                    found_node = curr
                    done = True
                else:
                    self._add_step(
                        report,
                        "Buscando nodo",
                        "Visitando "
                        + format_for_display(curr.value)
                        + " en busca de "
                        + format_for_display(val)
                        + ".",
                        RotationType.NONE,
                        -1,
                        {curr.id: NodeHighlight.VISIT},
                    )
                    if val < curr.value:
                        curr = curr.left
                    else:
                        curr = curr.right

            if found_node is not None:
                report.success = True
                if found_node.active:
                    state_txt = "Activo"
                else:
                    state_txt = "Inactivo"
                report.message = (
                    "Nodo "
                    + format_for_display(found_node.value)
                    + " encontrado (id="
                    + str(found_node.id)
                    + ", h="
                    + str(found_node.height)
                    + ", FE="
                    + str(found_node.balance_factor)
                    + ", estado="
                    + state_txt
                    + ")."
                )
                self._add_step(
                    report,
                    "Nodo encontrado",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {found_node.id: NodeHighlight.TARGET},
                )
            else:
                report.success = False
                report.message = (
                    "El valor " + format_for_display(val) + " no existe en el arbol."
                )
                self._add_step(
                    report,
                    "Nodo no encontrado",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {},
                )
            report.final_stats = self.get_stats()

        return report

    def remove(self, value):
        report = OperationReport("ELIMINAR")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: ingrese un numero valido."
            report.final_stats = self.get_stats()
        elif self._root is None:
            report.success = False
            report.message = "El arbol esta vacio."
            report.final_stats = self.get_stats()
        else:
            val = normalize_double(value)
            self._add_step(
                report,
                "Estado inicial",
                "Iniciando eliminacion del valor " + format_for_display(val) + ".",
                RotationType.NONE,
                -1,
                {},
            )
            curr = self._root
            target = None
            done = False

            while curr is not None and not done:
                if val == curr.value:
                    target = curr
                    done = True
                else:
                    self._add_step(
                        report,
                        "Buscando nodo a eliminar",
                        "Visitando " + format_for_display(curr.value) + ".",
                        RotationType.NONE,
                        -1,
                        {curr.id: NodeHighlight.VISIT},
                    )
                    if val < curr.value:
                        curr = curr.left
                    else:
                        curr = curr.right

            if target is None:
                report.success = False
                report.message = (
                    "No se puede eliminar: el valor "
                    + format_for_display(val)
                    + " no existe en el arbol."
                )
                report.final_stats = self.get_stats()
            elif self.is_effectively_blocked(target):
                report.success = False
                report.message = (
                    "Eliminacion bloqueada: el nodo "
                    + format_for_display(val)
                    + " esta desactivado o bajo un ancestro desactivado."
                )
                self._add_step(
                    report,
                    "Eliminacion rechazada (bloqueado)",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {target.id: NodeHighlight.BLOCKED},
                )
                report.final_stats = self.get_stats()
            else:
                # Si tiene 2 hijos, verificar primero si el sucesor inorden esta bloqueado
                successor = None
                successor_blocked = False
                if target.left is not None and target.right is not None:
                    successor = target.right
                    while successor.left is not None:
                        successor = successor.left
                    if self.is_effectively_blocked(successor):
                        successor_blocked = True

                if successor_blocked:
                    report.success = False
                    report.message = (
                        "Eliminacion bloqueada: el sucesor inorden ("
                        + format_for_display(successor.value)
                        + ") esta desactivado o bajo un ancestro desactivado."
                    )
                    self._add_step(
                        report,
                        "Eliminacion rechazada (sucesor bloqueado)",
                        report.message,
                        RotationType.NONE,
                        -1,
                        {
                            target.id: NodeHighlight.TARGET,
                            successor.id: NodeHighlight.BLOCKED,
                        },
                    )
                    report.final_stats = self.get_stats()
                else:
                    self._add_step(
                        report,
                        "Nodo localizado para eliminar",
                        "Se eliminara el nodo "
                        + format_for_display(target.value)
                        + " (id="
                        + str(target.id)
                        + ").",
                        RotationType.NONE,
                        -1,
                        {target.id: NodeHighlight.DELETED},
                    )

                    rebalance_start = None
                    if target.left is None or target.right is None:
                        child = None
                        if target.left is not None:
                            child = target.left
                        else:
                            child = target.right

                        parent = target.parent
                        if parent is None:
                            self._root = child
                        elif parent.left is target:
                            parent.left = child
                        else:
                            parent.right = child

                        if child is not None:
                            child.parent = parent

                        rebalance_start = parent
                        self._add_step(
                            report,
                            "Nodo desconectado",
                            "El nodo " + format_for_display(val) + " fue removido del arbol. Verificando equilibrio.",
                            RotationType.NONE,
                            -1,
                            {},
                        )
                    else:
                        # Reemplazo estructural conservando (id, value, active) del sucesor inorden
                        succ_parent = successor.parent
                        succ_right = successor.right
                        target_parent = target.parent
                        target_left = target.left
                        target_right = target.right

                        if succ_parent is target:
                            # Sucesor es hijo derecho directo de target
                            successor.left = target_left
                            if target_left is not None:
                                target_left.parent = successor
                            successor.parent = target_parent
                            if target_parent is None:
                                self._root = successor
                            elif target_parent.left is target:
                                target_parent.left = successor
                            else:
                                target_parent.right = successor
                            rebalance_start = successor
                        else:
                            # Desconectar sucesor de su posicion inferior
                            succ_parent.left = succ_right
                            if succ_right is not None:
                                succ_right.parent = succ_parent

                            # Colocar sucesor en la posicion de target
                            successor.left = target_left
                            if target_left is not None:
                                target_left.parent = successor
                            successor.right = target_right
                            if target_right is not None:
                                target_right.parent = successor
                            successor.parent = target_parent
                            if target_parent is None:
                                self._root = successor
                            elif target_parent.left is target:
                                target_parent.left = successor
                            else:
                                target_parent.right = successor
                            rebalance_start = succ_parent

                        self._add_step(
                            report,
                            "Reemplazo por sucesor inorden",
                            "El sucesor inorden "
                            + format_for_display(successor.value)
                            + " (id="
                            + str(successor.id)
                            + ") reemplazo estructuralmente a "
                            + format_for_display(val)
                            + ".",
                            RotationType.NONE,
                            -1,
                            {successor.id: NodeHighlight.MODIFIED},
                        )

                    if rebalance_start is not None:
                        self._rebalance_upward(rebalance_start, report)

                    self._add_step(
                        report,
                        "Eliminacion finalizada",
                        "Arbol AVL equilibrado tras eliminar "
                        + format_for_display(val)
                        + ".",
                        report.final_rotation,
                        -1,
                        {},
                    )
                    report.success = True
                    report.message = (
                        "Valor " + format_for_display(val) + " eliminado correctamente."
                    )
                    report.final_stats = self.get_stats()

        return report

    def modify(self, old_value, new_value):
        report = OperationReport("MODIFICAR")
        if not is_finite_float(old_value) or not is_finite_float(new_value):
            report.success = False
            report.message = "Error: valores numericos no finitos rechazados."
            report.final_stats = self.get_stats()
        elif self._root is None:
            report.success = False
            report.message = "El arbol esta vacio."
            report.final_stats = self.get_stats()
        else:
            old_v = normalize_double(old_value)
            new_v = normalize_double(new_value)
            target = self._find_node(old_v)
            if target is None:
                report.success = False
                report.message = (
                    "No se puede modificar: el valor "
                    + format_for_display(old_v)
                    + " no existe en el arbol."
                )
                report.final_stats = self.get_stats()
            elif self.is_effectively_blocked(target):
                report.success = False
                report.message = (
                    "Modificacion bloqueada: el nodo "
                    + format_for_display(old_v)
                    + " esta desactivado o bajo un ancestro desactivado."
                )
                self._add_step(
                    report,
                    "Modificacion rechazada (bloqueado)",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {target.id: NodeHighlight.BLOCKED},
                )
                report.final_stats = self.get_stats()
            elif old_v == new_v:
                report.success = False
                report.message = "El nuevo valor es igual al actual; no se realizaron cambios."
                self._add_step(
                    report,
                    "Modificacion sin cambios",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {target.id: NodeHighlight.TARGET},
                )
                report.final_stats = self.get_stats()
            else:
                dup = self._find_node(new_v)
                if dup is not None:
                    report.success = False
                    if dup.active:
                        report.message = (
                            "Modificacion rechazada: el nuevo valor "
                            + format_for_display(new_v)
                            + " ya existe en el arbol."
                        )
                    else:
                        report.message = (
                            "Modificacion rechazada: el nuevo valor "
                            + format_for_display(new_v)
                            + " ya existe en el arbol (en estado desactivado)."
                        )
                    self._add_step(
                        report,
                        "Modificacion rechazada (duplicado)",
                        report.message,
                        RotationType.NONE,
                        -1,
                        {dup.id: NodeHighlight.UNBALANCED},
                    )
                    report.final_stats = self.get_stats()
                else:
                    # Verificar si el sucesor inorden esta bloqueado en caso de 2 hijos
                    can_remove = True
                    if target.left is not None and target.right is not None:
                        succ = target.right
                        while succ.left is not None:
                            succ = succ.left
                        if self.is_effectively_blocked(succ):
                            can_remove = False

                    if not can_remove:
                        report.success = False
                        report.message = (
                            "Modificacion bloqueada: el sucesor inorden esta en una rama desactivada."
                        )
                        report.final_stats = self.get_stats()
                    else:
                        # Verificar que el punto de insercion del nuevo valor no este bloqueado
                        rem_rep = self.remove(old_v)
                        if not rem_rep.success:
                            report.success = False
                            report.message = rem_rep.message
                            report.steps = rem_rep.steps
                            report.final_stats = self.get_stats()
                        else:
                            ins_rep = self.insert(new_v)
                            if not ins_rep.success:
                                # Revertir si la insercion quedo bloqueada por ancestro inactivo
                                self.insert(old_v)
                                report.success = False
                                report.message = (
                                    "Modificacion revertida: " + ins_rep.message
                                )
                                report.final_stats = self.get_stats()
                            else:
                                combined_steps = []
                                idx = 1
                                for st in rem_rep.steps:
                                    combined_steps.append(
                                        OperationStep(
                                            step_index=idx,
                                            action_title=st.action_title,
                                            explanation=st.explanation,
                                            rotation_type=st.rotation_type,
                                            unbalanced_node_id=st.unbalanced_node_id,
                                            nodes=st.nodes,
                                        )
                                    )
                                    idx = idx + 1
                                for st in ins_rep.steps:
                                    combined_steps.append(
                                        OperationStep(
                                            step_index=idx,
                                            action_title=st.action_title,
                                            explanation=st.explanation,
                                            rotation_type=st.rotation_type,
                                            unbalanced_node_id=st.unbalanced_node_id,
                                            nodes=st.nodes,
                                        )
                                    )
                                    idx = idx + 1
                                report.steps = combined_steps
                                if ins_rep.final_rotation != RotationType.NONE:
                                    report.final_rotation = ins_rep.final_rotation
                                else:
                                    report.final_rotation = rem_rep.final_rotation
                                report.success = True
                                report.message = (
                                    "Valor modificado de "
                                    + format_for_display(old_v)
                                    + " a "
                                    + format_for_display(new_v)
                                    + " correctamente."
                                )
                                report.final_stats = self.get_stats()

        return report

    def query_node(self, value):
        res = NodeQueryResult()
        if is_finite_float(value):
            node = self._find_node(value)
            if node is not None:
                res.found = True
                res.node_id = node.id
                res.value = node.value
                res.height = node.height
                res.balance_factor = node.balance_factor
                res.active = node.active
                res.blocked_by_ancestor = self.is_blocked_by_ancestor(node)
                res.effectively_blocked = self.is_effectively_blocked(node)

                depth = 0
                p = node.parent
                while p is not None:
                    depth = depth + 1
                    p = p.parent
                res.depth = depth

                if node.parent is not None:
                    res.has_parent = True
                    res.parent_value = node.parent.value
                if node.left is not None:
                    res.has_left = True
                    res.left_value = node.left.value
                if node.right is not None:
                    res.has_right = True
                    res.right_value = node.right.value
        return res

    def _set_subtree_active(self, node, state, affected_ids):
        if node is not None:
            node.active = state
            affected_ids.append(node.id)
            self._set_subtree_active(node.left, state, affected_ids)
            self._set_subtree_active(node.right, state, affected_ids)

    def deactivate_node(self, value):
        report = OperationReport("DESACTIVAR NODO")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: valor numerico no finito."
            report.final_stats = self.get_stats()
        else:
            node = self._find_node(value)
            if node is None:
                report.success = False
                report.message = (
                    "Nodo " + format_for_display(value) + " no encontrado."
                )
                report.final_stats = self.get_stats()
            else:
                node.active = False
                report.success = True
                report.message = (
                    "Nodo "
                    + format_for_display(node.value)
                    + " desactivado individualmente."
                )
                self._add_step(
                    report,
                    "Nodo desactivado",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {node.id: NodeHighlight.INACTIVE},
                )
                report.final_stats = self.get_stats()
        return report

    def deactivate_subtree(self, value):
        report = OperationReport("DESACTIVAR SUBARBOL")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: valor numerico no finito."
            report.final_stats = self.get_stats()
        else:
            node = self._find_node(value)
            if node is None:
                report.success = False
                report.message = (
                    "Nodo " + format_for_display(value) + " no encontrado."
                )
                report.final_stats = self.get_stats()
            else:
                affected = []
                self._set_subtree_active(node, False, affected)
                hl = {}
                for nid in affected:
                    hl[nid] = NodeHighlight.INACTIVE
                report.success = True
                report.message = (
                    "Subarbol de "
                    + format_for_display(node.value)
                    + " desactivado en cascada ("
                    + str(len(affected))
                    + " nodos)."
                )
                self._add_step(
                    report,
                    "Subarbol desactivado",
                    report.message,
                    RotationType.NONE,
                    -1,
                    hl,
                )
                report.final_stats = self.get_stats()
        return report

    def reactivate_node(self, value):
        report = OperationReport("REACTIVAR NODO")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: valor numerico no finito."
            report.final_stats = self.get_stats()
        else:
            node = self._find_node(value)
            if node is None:
                report.success = False
                report.message = (
                    "Nodo " + format_for_display(value) + " no encontrado."
                )
                report.final_stats = self.get_stats()
            else:
                node.active = True
                report.success = True
                if self.is_blocked_by_ancestor(node):
                    report.message = (
                        "Nodo "
                        + format_for_display(node.value)
                        + " reactivado, pero sigue bloqueado porque un nodo superior esta desactivado."
                    )
                else:
                    report.message = (
                        "Nodo "
                        + format_for_display(node.value)
                        + " reactivado individualmente."
                    )
                self._add_step(
                    report,
                    "Nodo reactivado",
                    report.message,
                    RotationType.NONE,
                    -1,
                    {node.id: NodeHighlight.TARGET},
                )
                report.final_stats = self.get_stats()
        return report

    def reactivate_subtree(self, value):
        report = OperationReport("REACTIVAR SUBARBOL")
        if not is_finite_float(value):
            report.success = False
            report.message = "Error: valor numerico no finito."
            report.final_stats = self.get_stats()
        else:
            node = self._find_node(value)
            if node is None:
                report.success = False
                report.message = (
                    "Nodo " + format_for_display(value) + " no encontrado."
                )
                report.final_stats = self.get_stats()
            else:
                affected = []
                self._set_subtree_active(node, True, affected)
                hl = {}
                for nid in affected:
                    hl[nid] = NodeHighlight.TARGET
                report.success = True
                if self.is_blocked_by_ancestor(node):
                    report.message = (
                        "Subarbol de "
                        + format_for_display(node.value)
                        + " reactivado ("
                        + str(len(affected))
                        + " nodos), pero permanece bloqueado porque un nodo superior esta desactivado."
                    )
                else:
                    report.message = (
                        "Subarbol de "
                        + format_for_display(node.value)
                        + " reactivado en cascada ("
                        + str(len(affected))
                        + " nodos)."
                    )
                self._add_step(
                    report,
                    "Subarbol reactivado",
                    report.message,
                    RotationType.NONE,
                    -1,
                    hl,
                )
                report.final_stats = self.get_stats()
        return report

    def _verify_rec(self, node, expected_parent, min_bound, max_bound, seen_ids):
        ok = True
        err = ""
        height = 0

        if node is not None:
            if node.parent is not expected_parent:
                ok = False
                err = "Integridad de puntero parent rota en nodo id=" + str(node.id)
            elif node.id in seen_ids:
                ok = False
                err = "Identificador duplicado o ciclo detectado: id=" + str(node.id)
            elif min_bound is not None and node.value <= min_bound:
                ok = False
                err = "Violacion BST (limite inferior) en valor " + format_for_display(node.value)
            elif max_bound is not None and node.value >= max_bound:
                ok = False
                err = "Violacion BST (limite superior) en valor " + format_for_display(node.value)
            else:
                seen_ids.add(node.id)
                l_ok, l_err, lh = self._verify_rec(
                    node.left, node, min_bound, node.value, seen_ids
                )
                if not l_ok:
                    ok = False
                    err = l_err
                else:
                    r_ok, r_err, rh = self._verify_rec(
                        node.right, node, node.value, max_bound, seen_ids
                    )
                    if not r_ok:
                        ok = False
                        err = r_err
                    else:
                        if lh >= rh:
                            expected_h = 1 + lh
                        else:
                            expected_h = 1 + rh
                        expected_bf = lh - rh

                        if node.height != expected_h:
                            ok = False
                            err = (
                                "Altura inconsistente en nodo "
                                + format_for_display(node.value)
                                + ": almacenada="
                                + str(node.height)
                                + ", esperada="
                                + str(expected_h)
                            )
                        elif node.balance_factor != expected_bf:
                            ok = False
                            err = (
                                "FE inconsistente en nodo "
                                + format_for_display(node.value)
                                + ": almacenado="
                                + str(node.balance_factor)
                                + ", esperado="
                                + str(expected_bf)
                            )
                        elif abs(expected_bf) > 1:
                            ok = False
                            err = (
                                "Desequilibrio AVL (|FE|>1) en nodo "
                                + format_for_display(node.value)
                                + ": FE="
                                + str(expected_bf)
                            )
                        else:
                            height = expected_h

        return ok, err, height

    def verify_avl_invariants(self):
        seen_ids = set()
        ok, err, _ = self._verify_rec(self._root, None, None, None, seen_ids)
        return ok, err

    def _recompute_postorder(self, node):
        if node is not None:
            self._recompute_postorder(node.left)
            self._recompute_postorder(node.right)
            self._update_node_metrics(node)

    def _adopt_structure(self, new_root, new_next_id):
        self._root = new_root
        self._next_node_id = new_next_id


# ============================================================================
# CAPA 3: PERSISTENCIA ESTRUCTURAL .JSON (JsonPersistence)
# ============================================================================

class JsonPersistence:
    EXPECTED_ROOT_KEYS = {"version", "format", "root_index", "next_id", "nodes"}
    EXPECTED_NODE_KEYS = {"id", "value", "active", "left", "right"}

    @staticmethod
    def has_json_extension(filepath):
        valid = False
        if isinstance(filepath, str):
            valid = filepath.strip().lower().endswith(".json")
        return valid

    @staticmethod
    def validate_json_schema(data):
        ok = False
        err_msg = ""
        if not isinstance(data, dict):
            err_msg = "El archivo seleccionado no tiene un formato valido."
        elif set(data.keys()) != JsonPersistence.EXPECTED_ROOT_KEYS:
            err_msg = (
                "El archivo JSON no coincide con la estructura de arbol AVL del programa."
            )
        elif data.get("version") != "1.0":
            err_msg = "La version del archivo no es compatible con este programa."
        elif data.get("format") != "structural_indexed":
            err_msg = "El formato del archivo no corresponde a un arbol AVL guardado por esta aplicacion."
        elif not JsonPersistence._is_strict_int(data.get("next_id")):
            err_msg = "Campo 'next_id' invalido: debe ser entero positivo."
        elif not isinstance(data.get("nodes"), list):
            err_msg = "Campo 'nodes' invalido: debe ser una lista."
        else:
            raw_nodes = data["nodes"]
            idx = 0
            while idx < len(raw_nodes) and err_msg == "":
                item = raw_nodes[idx]
                if not isinstance(item, dict):
                    err_msg = "Nodo en indice " + str(idx) + " no es un objeto."
                elif set(item.keys()) != JsonPersistence.EXPECTED_NODE_KEYS:
                    err_msg = (
                        "El nodo indice "
                        + str(idx)
                        + " no coincide con la estructura AVL esperada (claves invalidas)."
                    )
                idx = idx + 1
            if err_msg == "":
                ok = True
        return ok, err_msg

    @staticmethod
    def _collect_nodes_preorder(node, node_list, index_map):
        if node is not None:
            idx = len(node_list)
            node_list.append(node)
            index_map[node.id] = idx
            JsonPersistence._collect_nodes_preorder(node.left, node_list, index_map)
            JsonPersistence._collect_nodes_preorder(node.right, node_list, index_map)

    @staticmethod
    def save_to_file(tree, filepath):
        ok = False
        err_msg = ""

        if not JsonPersistence.has_json_extension(filepath):
            err_msg = "Extension invalida: solo se permiten archivos .json."
        else:
            node_list = []
            index_map = {}
            JsonPersistence._collect_nodes_preorder(tree.get_root(), node_list, index_map)

            serialized_nodes = []
            for node in node_list:
                left_idx = None
                if node.left is not None:
                    left_idx = index_map[node.left.id]
                right_idx = None
                if node.right is not None:
                    right_idx = index_map[node.right.id]
                serialized_nodes.append(
                    {
                        "id": node.id,
                        "value": normalize_double(node.value),
                        "active": bool(node.active),
                        "left": left_idx,
                        "right": right_idx,
                    }
                )

            root_idx = None
            if len(node_list) > 0:
                root_idx = 0

            payload = {
                "version": "1.0",
                "format": "structural_indexed",
                "root_index": root_idx,
                "next_id": tree.get_next_node_id(),
                "nodes": serialized_nodes,
            }

            try:
                with open(filepath, "w", encoding="utf-8") as fh:
                    json.dump(payload, fh, indent=2, allow_nan=False)
                ok = True
            except OSError as exc:
                err_msg = "Error al guardar archivo JSON: " + str(exc)
            except ValueError as exc:
                err_msg = "Error al serializar datos JSON: " + str(exc)

        return ok, err_msg

    @staticmethod
    def _is_strict_int(val):
        return isinstance(val, int) and not isinstance(val, bool)

    @staticmethod
    def _is_strict_number(val):
        return isinstance(val, (int, float)) and not isinstance(val, bool)

    @staticmethod
    def load_from_file(tree, filepath):
        ok = False
        err_msg = ""

        if not JsonPersistence.has_json_extension(filepath):
            err_msg = "Extension invalida: solo se permiten archivos .json."

        data = None
        if err_msg == "":
            try:
                with open(filepath, "r", encoding="utf-8") as fh:
                    data = json.load(fh)
            except OSError as exc:
                err_msg = "No se pudo abrir el archivo JSON: " + str(exc)
            except ValueError as exc:
                err_msg = "Archivo JSON malformado: " + str(exc)

        if data is not None and err_msg == "":
            schema_ok, schema_err = JsonPersistence.validate_json_schema(data)
            if not schema_ok:
                err_msg = schema_err
            else:
                next_id = data["next_id"]
                raw_nodes = data["nodes"]
                root_index = data.get("root_index")
                count = len(raw_nodes)

                if next_id < 1:
                    err_msg = "Campo 'next_id' debe ser >= 1."
                elif count == 0:
                    if root_index is not None:
                        err_msg = "Arbol vacio debe tener 'root_index' en null."
                    else:
                        tree._adopt_structure(None, next_id)
                        ok = True
                else:
                    if not JsonPersistence._is_strict_int(root_index) or root_index < 0 or root_index >= count:
                        err_msg = "Campo 'root_index' fuera de rango o invalido."
                    else:
                        nodes = []
                        left_indices = []
                        right_indices = []
                        seen_ids = set()
                        seen_values = set()
                        max_id = 0
                        idx = 0

                        while idx < count and err_msg == "":
                            item = raw_nodes[idx]
                            if not isinstance(item, dict):
                                err_msg = "Nodo en indice " + str(idx) + " no es un objeto."
                            else:
                                nid = item.get("id")
                                val = item.get("value")
                                active = item.get("active")
                                l_idx = item.get("left")
                                r_idx = item.get("right")

                                if not JsonPersistence._is_strict_int(nid) or nid < 1:
                                    err_msg = "ID invalido en nodo indice " + str(idx) + "."
                                elif nid in seen_ids:
                                    err_msg = "ID duplicado en archivo: " + str(nid) + "."
                                elif not is_finite_float(val):
                                    err_msg = "El archivo contiene un numero no valido o fuera de rango en el elemento " + str(idx) + "."
                                elif not isinstance(active, bool):
                                    err_msg = "Campo 'active' invalido en nodo indice " + str(idx) + "."
                                elif l_idx is not None and (not JsonPersistence._is_strict_int(l_idx) or l_idx < 0 or l_idx >= count):
                                    err_msg = "Indice 'left' invalido en nodo indice " + str(idx) + "."
                                elif r_idx is not None and (not JsonPersistence._is_strict_int(r_idx) or r_idx < 0 or r_idx >= count):
                                    err_msg = "Indice 'right' invalido en nodo indice " + str(idx) + "."
                                else:
                                    norm_val = normalize_double(val)
                                    if norm_val in seen_values:
                                        err_msg = "Valor duplicado en archivo: " + format_for_display(norm_val) + "."
                                    else:
                                        seen_ids.add(nid)
                                        seen_values.add(norm_val)
                                        if nid > max_id:
                                            max_id = nid
                                        node_obj = AVLNode(nid, norm_val)
                                        node_obj.active = active
                                        nodes.append(node_obj)
                                        left_indices.append(l_idx)
                                        right_indices.append(r_idx)
                            idx = idx + 1

                        if err_msg == "" and next_id <= max_id:
                            err_msg = (
                                "Campo 'next_id' ("
                                + str(next_id)
                                + ") debe ser estrictamente mayor que max(id) ("
                                + str(max_id)
                                + ")."
                            )

                        if err_msg == "":
                            # Validar grafo conectado aciclico con unico padre
                            parent_count = [0] * count
                            i = 0
                            while i < count and err_msg == "":
                                li = left_indices[i]
                                ri = right_indices[i]
                                if li is not None:
                                    if li == i:
                                        err_msg = "Autociclo detectado en nodo indice " + str(i) + "."
                                    else:
                                        parent_count[li] = parent_count[li] + 1
                                        nodes[i].left = nodes[li]
                                        nodes[li].parent = nodes[i]
                                if err_msg == "" and ri is not None:
                                    if ri == i:
                                        err_msg = "Autociclo detectado en nodo indice " + str(i) + "."
                                    elif li is not None and ri == li:
                                        err_msg = "Hijo compartido detectado en nodo indice " + str(i) + "."
                                    else:
                                        parent_count[ri] = parent_count[ri] + 1
                                        nodes[i].right = nodes[ri]
                                        nodes[ri].parent = nodes[i]
                                i = i + 1

                            if err_msg == "":
                                if parent_count[root_index] != 0:
                                    err_msg = "La raiz tiene un padre asignado (ciclo detectado)."
                                else:
                                    j = 0
                                    while j < count and err_msg == "":
                                        if j != root_index and parent_count[j] != 1:
                                            err_msg = "Estructura invalida: nodo huerfano o con multiples padres en indice " + str(j) + "."
                                        j = j + 1

                            if err_msg == "":
                                # Verificar alcanzabilidad desde root_index sin ciclos
                                visited = [False] * count
                                stack = [root_index]
                                visited_count = 0
                                while len(stack) > 0 and err_msg == "":
                                    curr_i = stack.pop()
                                    if visited[curr_i]:
                                        err_msg = "Ciclo detectado en la estructura del arbol."
                                    else:
                                        visited[curr_i] = True
                                        visited_count = visited_count + 1
                                        if left_indices[curr_i] is not None:
                                            stack.append(left_indices[curr_i])
                                        if right_indices[curr_i] is not None:
                                            stack.append(right_indices[curr_i])

                                if err_msg == "" and visited_count != count:
                                    err_msg = "Existen nodos inalcanzables desde la raiz."

                            if err_msg == "":
                                temp_tree = AVLTree()
                                temp_tree._adopt_structure(nodes[root_index], next_id)
                                temp_tree._recompute_postorder(nodes[root_index])
                                inv_ok, inv_err = temp_tree.verify_avl_invariants()
                                if not inv_ok:
                                    err_msg = "Los datos del archivo no forman un arbol AVL valido o equilibrado: " + inv_err
                                else:
                                    tree._adopt_structure(nodes[root_index], next_id)
                                    ok = True

        return ok, err_msg


# ============================================================================
# CAPA 4: MOTOR DE LAYOUT ANTI-SOLAPAMIENTO (TreeLayoutEngine)
# ============================================================================

class NodeVisualCoords:
    def __init__(
        self,
        node_id,
        value,
        label,
        height,
        balance_factor,
        active,
        effectively_blocked,
        highlight,
        world_x,
        world_y,
        screen_x,
        screen_y,
        radius,
        font_size,
        parent_id,
        left_id,
        right_id,
    ):
        self.node_id = node_id
        self.value = value
        self.label = label
        self.height = height
        self.balance_factor = balance_factor
        self.active = active
        self.effectively_blocked = effectively_blocked
        self.highlight = highlight
        self.world_x = world_x
        self.world_y = world_y
        self.screen_x = screen_x
        self.screen_y = screen_y
        self.radius = radius
        self.font_size = font_size
        self.parent_id = parent_id
        self.left_id = left_id
        self.right_id = right_id


class TreeLayoutEngine:
    def __init__(self):
        self.base_h_step = 76.0
        self.base_v_step = 94.0
        self.base_radius = 27.0

    def _assign_inorder_world_pos(
        self, node_id, depth, by_id, counter_box, world_pos, max_depth_box
    ):
        if node_id != -1 and node_id in by_id:
            snap = by_id[node_id]
            if depth > max_depth_box[0]:
                max_depth_box[0] = depth
            self._assign_inorder_world_pos(
                snap.left_id, depth + 1, by_id, counter_box, world_pos, max_depth_box
            )
            col_idx = counter_box[0]
            counter_box[0] = col_idx + 1
            world_pos[node_id] = (
                float(col_idx) * self.base_h_step,
                float(depth) * self.base_v_step,
            )
            self._assign_inorder_world_pos(
                snap.right_id, depth + 1, by_id, counter_box, world_pos, max_depth_box
            )

    def compute_layout(self, snapshot_nodes, canvas_width, canvas_height):
        coords_map = {}
        if len(snapshot_nodes) > 0:
            by_id = {}
            root_id = -1
            for snap in snapshot_nodes:
                by_id[snap.id] = snap
                if snap.parent_id == -1:
                    root_id = snap.id

            if root_id == -1:
                root_id = snapshot_nodes[0].id

            counter_box = [0]
            max_depth_box = [0]
            world_pos = {}
            self._assign_inorder_world_pos(
                root_id, 0, by_id, counter_box, world_pos, max_depth_box
            )

            # Fallback por si quedara algun nodo fuera del subarbol raiz
            for snap in snapshot_nodes:
                if snap.id not in world_pos:
                    col_idx = counter_box[0]
                    counter_box[0] = col_idx + 1
                    world_pos[snap.id] = (
                        float(col_idx) * self.base_h_step,
                        0.0,
                    )

            xs = []
            ys = []
            for nid in world_pos:
                wx, wy = world_pos[nid]
                xs.append(wx)
                ys.append(wy)

            min_x = min(xs)
            max_x = max(xs)
            min_y = min(ys)
            max_y = max(ys)

            span_x = (max_x - min_x) + (2.0 * self.base_radius)
            span_y = (max_y - min_y) + (2.0 * self.base_radius)

            safe_w = float(canvas_width)
            if safe_w < 240.0:
                safe_w = 240.0
            safe_h = float(canvas_height)
            if safe_h < 180.0:
                safe_h = 180.0

            margin_x = 36.0
            margin_y = 34.0
            avail_w = safe_w - (2.0 * margin_x)
            avail_h = safe_h - (2.0 * margin_y)
            if avail_w < 80.0:
                avail_w = 80.0
            if avail_h < 80.0:
                avail_h = 80.0

            scale_x = avail_w / span_x
            scale_y = avail_h / span_y
            scale = scale_x
            if scale_y < scale:
                scale = scale_y
            if scale > 1.15:
                scale = 1.15
            if scale < 0.25:
                scale = 0.25

            radius = self.base_radius * scale
            if radius > 29.0:
                radius = 29.0
            if radius < 13.0:
                radius = 13.0

            font_size = int(round(10.0 * scale))
            if font_size > 11:
                font_size = 11
            if font_size < 7:
                font_size = 7

            max_label_chars = int((radius * 2.0) / 6.2)
            if max_label_chars < 4:
                max_label_chars = 4
            if max_label_chars > 12:
                max_label_chars = 12

            center_wx = (min_x + max_x) / 2.0
            center_wy = (min_y + max_y) / 2.0
            center_sx = safe_w / 2.0
            center_sy = safe_h / 2.0

            for snap in snapshot_nodes:
                wx, wy = world_pos[snap.id]
                sx = center_sx + ((wx - center_wx) * scale)
                sy = center_sy + ((wy - center_wy) * scale)
                lbl = format_for_display(snap.value, max_len=max_label_chars)
                coords_map[snap.id] = NodeVisualCoords(
                    node_id=snap.id,
                    value=snap.value,
                    label=lbl,
                    height=snap.height,
                    balance_factor=snap.balance_factor,
                    active=snap.active,
                    effectively_blocked=snap.effectively_blocked,
                    highlight=snap.highlight,
                    world_x=wx,
                    world_y=wy,
                    screen_x=sx,
                    screen_y=sy,
                    radius=radius,
                    font_size=font_size,
                    parent_id=snap.parent_id,
                    left_id=snap.left_id,
                    right_id=snap.right_id,
                )

        return coords_map


# ============================================================================
# CAPA 4B: CAMARA INTERACTIVA Y CONTROLADOR DE ANIMACIONES (ETAPA 10)
# ============================================================================

class CanvasCamera:
    def __init__(self):
        self.zoom = 1.0
        self.pan_x = 0.0
        self.pan_y = 0.0
        self.min_zoom = 0.22
        self.max_zoom = 3.0
        self.manual_view = False

    def world_to_screen(self, wx, wy):
        sx = (wx * self.zoom) + self.pan_x
        sy = (wy * self.zoom) + self.pan_y
        return sx, sy

    def screen_to_world(self, sx, sy):
        wx = (sx - self.pan_x) / self.zoom
        wy = (sy - self.pan_y) / self.zoom
        return wx, wy

    def zoom_at(self, screen_x, screen_y, factor):
        new_zoom = self.zoom * factor
        if new_zoom < self.min_zoom:
            new_zoom = self.min_zoom
        if new_zoom > self.max_zoom:
            new_zoom = self.max_zoom
        if new_zoom != self.zoom:
            wx, wy = self.screen_to_world(screen_x, screen_y)
            self.zoom = new_zoom
            self.pan_x = screen_x - (wx * self.zoom)
            self.pan_y = screen_y - (wy * self.zoom)
            self.manual_view = True

    def pan_by(self, dx, dy):
        self.pan_x = self.pan_x + dx
        self.pan_y = self.pan_y + dy
        self.manual_view = True

    def fit_to_coords(self, coords_map, canvas_width, canvas_height, base_radius):
        if len(coords_map) > 0:
            xs = []
            ys = []
            for nid in coords_map:
                c = coords_map[nid]
                xs.append(c.world_x)
                ys.append(c.world_y)
            min_x = min(xs)
            max_x = max(xs)
            min_y = min(ys)
            max_y = max(ys)

            span_x = (max_x - min_x) + (2.4 * base_radius)
            span_y = (max_y - min_y) + (2.6 * base_radius) + 22.0

            safe_w = float(canvas_width)
            if safe_w < 240.0:
                safe_w = 240.0
            safe_h = float(canvas_height)
            if safe_h < 180.0:
                safe_h = 180.0

            avail_w = safe_w - 64.0
            avail_h = safe_h - 60.0
            if avail_w < 80.0:
                avail_w = 80.0
            if avail_h < 80.0:
                avail_h = 80.0

            scale_x = avail_w / span_x
            scale_y = avail_h / span_y
            scale = scale_x
            if scale_y < scale:
                scale = scale_y
            if scale > 2.2:
                scale = 2.2
            if scale < self.min_zoom:
                scale = self.min_zoom

            center_wx = (min_x + max_x) / 2.0
            center_wy = (min_y + max_y) / 2.0
            self.zoom = scale
            self.pan_x = (safe_w / 2.0) - (center_wx * self.zoom)
            self.pan_y = (safe_h / 2.0) - (center_wy * self.zoom)
            self.manual_view = False

    def center_to_coords(self, coords_map, canvas_width, canvas_height):
        if len(coords_map) > 0:
            xs = []
            ys = []
            for nid in coords_map:
                c = coords_map[nid]
                xs.append(c.world_x)
                ys.append(c.world_y)
            center_wx = (min(xs) + max(xs)) / 2.0
            center_wy = (min(ys) + max(ys)) / 2.0
            safe_w = float(canvas_width)
            if safe_w < 240.0:
                safe_w = 240.0
            safe_h = float(canvas_height)
            if safe_h < 180.0:
                safe_h = 180.0
            self.pan_x = (safe_w / 2.0) - (center_wx * self.zoom)
            self.pan_y = (safe_h / 2.0) - (center_wy * self.zoom)

    def apply_to_coords(self, coords_map, base_radius):
        out = {}
        radius = base_radius * self.zoom
        if radius > 46.0:
            radius = 46.0
        if radius < 11.0:
            radius = 11.0

        font_size = int(round(10.0 * self.zoom))
        if font_size > 16:
            font_size = 16
        if font_size < 7:
            font_size = 7

        max_label_chars = int((radius * 2.0) / 6.2)
        if max_label_chars < 4:
            max_label_chars = 4
        if max_label_chars > 14:
            max_label_chars = 14

        for nid in coords_map:
            c = coords_map[nid]
            sx, sy = self.world_to_screen(c.world_x, c.world_y)
            lbl = format_for_display(c.value, max_len=max_label_chars)
            out[nid] = NodeVisualCoords(
                node_id=c.node_id,
                value=c.value,
                label=lbl,
                height=c.height,
                balance_factor=c.balance_factor,
                active=c.active,
                effectively_blocked=c.effectively_blocked,
                highlight=c.highlight,
                world_x=c.world_x,
                world_y=c.world_y,
                screen_x=sx,
                screen_y=sy,
                radius=radius,
                font_size=font_size,
                parent_id=c.parent_id,
                left_id=c.left_id,
                right_id=c.right_id,
            )
        return out


class PlaybackState:
    IDLE = "IDLE"
    PLAYING = "PLAYING"
    PAUSED = "PAUSED"
    STEPPING = "STEPPING"


class AnimationController:
    def __init__(self, app):
        self.app = app
        self.state = PlaybackState.IDLE
        self.report = None
        self.step_index = 0
        self.from_world_coords = {}
        self.to_world_coords = {}
        self.interp_frame = 0
        self.total_interp_frames = 12
        self.speed_multiplier = 1.0
        self.after_id = None
        self.in_hold_phase = False

    def is_animating(self):
        return self.state != PlaybackState.IDLE

    def set_speed(self, mult):
        val = float(mult)
        if val < 0.4:
            val = 0.4
        if val > 3.0:
            val = 3.0
        self.speed_multiplier = val

    def cancel(self):
        if self.after_id is not None:
            self.app.after_cancel(self.after_id)
            self.after_id = None

    @staticmethod
    def interpolate_world_coords(from_coords, to_coords, progress):
        t = float(progress)
        if t < 0.0:
            t = 0.0
        if t > 1.0:
            t = 1.0

        inv_t = 1.0 - t
        result = {}
        for nid in to_coords:
            dst = to_coords[nid]
            if nid in from_coords:
                src = from_coords[nid]
                wx = (inv_t * src.world_x) + (t * dst.world_x)
                wy = (inv_t * src.world_y) + (t * dst.world_y)
            else:
                start_wx = dst.world_x
                start_wy = dst.world_y - 36.0
                if dst.parent_id != -1 and dst.parent_id in from_coords:
                    p_src = from_coords[dst.parent_id]
                    start_wx = p_src.world_x
                    start_wy = p_src.world_y
                wx = (inv_t * start_wx) + (t * dst.world_x)
                wy = (inv_t * start_wy) + (t * dst.world_y)

            result[nid] = NodeVisualCoords(
                node_id=dst.node_id,
                value=dst.value,
                label=dst.label,
                height=dst.height,
                balance_factor=dst.balance_factor,
                active=dst.active,
                effectively_blocked=dst.effectively_blocked,
                highlight=dst.highlight,
                world_x=wx,
                world_y=wy,
                screen_x=dst.screen_x,
                screen_y=dst.screen_y,
                radius=dst.radius,
                font_size=dst.font_size,
                parent_id=dst.parent_id,
                left_id=dst.left_id,
                right_id=dst.right_id,
            )
        return result

    def start_playback(self, report, prev_snapshot):
        self.cancel()
        self.report = report
        self.step_index = 0
        self.in_hold_phase = False

        if report is None or len(report.steps) == 0:
            self.state = PlaybackState.IDLE
            self.app.on_animation_finished(report)
        else:
            w, h = self.app.get_canvas_dimensions()
            self.from_world_coords = self.app.layout_engine.compute_layout(prev_snapshot, w, h)
            self.state = PlaybackState.PLAYING
            self.app.set_controls_locked(True)
            self._begin_current_step()

    def _begin_current_step(self):
        if self.report is not None and self.step_index < len(self.report.steps):
            step = self.report.steps[self.step_index]
            w, h = self.app.get_canvas_dimensions()
            self.app.current_snapshot = step.nodes
            self.to_world_coords = self.app.layout_engine.compute_layout(step.nodes, w, h)
            self.interp_frame = 0
            self.in_hold_phase = False
            self.app.update_step_banner(step, len(self.report.steps))
            self.app.update_playback_buttons()
            if not self.app.camera.manual_view:
                self.app.camera.fit_to_coords(
                    self.to_world_coords, w, h, self.app.layout_engine.base_radius
                )
            self._tick_frame()
        else:
            self._finish_playback()

    def _tick_frame(self):
        self.after_id = None
        if self.state == PlaybackState.PLAYING or self.state == PlaybackState.STEPPING:
            self.interp_frame = self.interp_frame + 1
            progress = float(self.interp_frame) / float(self.total_interp_frames)
            blended = AnimationController.interpolate_world_coords(
                self.from_world_coords, self.to_world_coords, progress
            )
            self.app.render_world_coords(blended)

            if self.interp_frame < self.total_interp_frames:
                frame_ms = int(round(28.0 / self.speed_multiplier))
                if frame_ms < 12:
                    frame_ms = 12
                self.after_id = self.app.after(frame_ms, self._tick_frame)
            else:
                self.from_world_coords = self.to_world_coords
                if self.state == PlaybackState.STEPPING:
                    self.state = PlaybackState.PAUSED
                    self.app.update_playback_buttons()
                else:
                    self.in_hold_phase = True
                    hold_ms = int(round(650.0 / self.speed_multiplier))
                    if hold_ms < 160:
                        hold_ms = 160
                    self.after_id = self.app.after(hold_ms, self._after_step_hold)

    def _after_step_hold(self):
        self.after_id = None
        self.in_hold_phase = False
        if self.state == PlaybackState.PLAYING:
            self.step_index = self.step_index + 1
            if self.report is not None and self.step_index < len(self.report.steps):
                self._begin_current_step()
            else:
                self._finish_playback()

    def pause_playback(self):
        if self.state == PlaybackState.PLAYING:
            self.cancel()
            self.state = PlaybackState.PAUSED
            self.app.update_playback_buttons()

    def resume_playback(self):
        if self.state == PlaybackState.PAUSED:
            self.state = PlaybackState.PLAYING
            self.app.update_playback_buttons()
            if self.in_hold_phase or self.interp_frame >= self.total_interp_frames:
                self.step_index = self.step_index + 1
                if self.report is not None and self.step_index < len(self.report.steps):
                    self._begin_current_step()
                else:
                    self._finish_playback()
            else:
                self._tick_frame()

    def step_forward(self):
        if self.is_animating():
            self.cancel()
            self.state = PlaybackState.STEPPING
            self.app.update_playback_buttons()
            if self.interp_frame < self.total_interp_frames and not self.in_hold_phase:
                self.interp_frame = self.total_interp_frames - 1
                self._tick_frame()
            else:
                self.step_index = self.step_index + 1
                if self.report is not None and self.step_index < len(self.report.steps):
                    self._begin_current_step()
                else:
                    self._finish_playback()

    def step_backward(self):
        if self.is_animating() and self.report is not None:
            if self.step_index > 0:
                self.cancel()
                self.from_world_coords = self.app.current_world_coords
                self.step_index = self.step_index - 1
                self.state = PlaybackState.STEPPING
                self.app.update_playback_buttons()
                self._begin_current_step()

    def skip_to_end(self):
        if self.is_animating():
            self.cancel()
            self._finish_playback()

    def _finish_playback(self):
        self.cancel()
        finished_report = self.report
        self.state = PlaybackState.IDLE
        self.report = None
        self.in_hold_phase = False
        self.app.set_controls_locked(False)
        self.app.on_animation_finished(finished_report)


# ============================================================================
# CAPA 5: INTERFAZ GRAFICA DE ESCRITORIO (CustomTkinter + tk.Canvas)
# ============================================================================

APP_DIR = os.path.dirname(os.path.abspath(__file__))
CONFIG_PATH = os.path.join(APP_DIR, "paa_config.json")
ICON_PATH = os.path.normpath(os.path.join(APP_DIR, "..", "docs", "images", "paa.ico"))


def set_windows_app_id():
    if sys.platform == "win32":
        try:
            ctypes.windll.shell32.SetCurrentProcessExplicitAppUserModelID(
                "PAA.AVL.DesktopApp.1"
            )
        except Exception:
            pass


def apply_window_icon(win):
    if os.path.exists(ICON_PATH):
        def _set_ico():
            try:
                if win.winfo_exists():
                    win.iconbitmap(ICON_PATH)
            except tk.TclError:
                pass

        _set_ico()
        win.after(250, _set_ico)


def load_app_config():
    cfg = {
        "theme_mode": "system",
        "step_by_step_mode": True,
        "speed_multiplier": 1.0,
    }
    if os.path.exists(CONFIG_PATH):
        try:
            with open(CONFIG_PATH, "r", encoding="utf-8") as fh:
                data = json.load(fh)
            if isinstance(data, dict):
                mode = data.get("theme_mode")
                if mode == "system" or mode == "light" or mode == "dark":
                    cfg["theme_mode"] = mode
                step_mode = data.get("step_by_step_mode")
                if isinstance(step_mode, bool):
                    cfg["step_by_step_mode"] = step_mode
                spd = data.get("speed_multiplier")
                if not isinstance(spd, bool) and isinstance(spd, (int, float)):
                    fspd = float(spd)
                    if fspd < 0.5:
                        fspd = 0.5
                    if fspd > 2.5:
                        fspd = 2.5
                    cfg["speed_multiplier"] = fspd
        except (OSError, ValueError):
            cfg["theme_mode"] = "system"
    return cfg


def save_app_config(cfg):
    try:
        with open(CONFIG_PATH, "w", encoding="utf-8") as fh:
            json.dump(cfg, fh, indent=2)
    except OSError:
        cfg_ok = False


class AVLApp(ctk.CTk):
    def __init__(self, skip_startup=False):
        set_windows_app_id()
        super().__init__()
        apply_window_icon(self)
        self.app_config = load_app_config()
        self.theme_mode = self.app_config["theme_mode"]
        ctk.set_appearance_mode(self.theme_mode)
        ctk.set_default_color_theme("blue")

        self.title("Programa de Aprendizaje de Arboles AVL (PAA) - Python")
        win_w = 1280
        win_h = 760
        sw = self.winfo_screenwidth()
        sh = self.winfo_screenheight()
        pos_x = int((sw - win_w) / 2)
        pos_y = int((sh - win_h) / 2)
        if pos_x < 0:
            pos_x = 0
        if pos_y < 0:
            pos_y = 0
        self.geometry(str(win_w) + "x" + str(win_h) + "+" + str(pos_x) + "+" + str(pos_y))
        self.minsize(920, 600)
        self.configure(fg_color=("#F4F6F9", "#0B1120"))

        self.tree = AVLTree()
        self.layout_engine = TreeLayoutEngine()
        self.camera = CanvasCamera()
        self.anim_controller = AnimationController(self)

        self.current_file = ""
        self.current_snapshot = []
        self.current_world_coords = {}
        self.current_coords = {}
        self.selected_node_id = -1
        self.resize_after_id = None
        self.exit_after_id = None
        self.active_popup = None
        self.step_by_step_mode = self.app_config["step_by_step_mode"]
        self.anim_controller.set_speed(self.app_config["speed_multiplier"])
        self.last_status_message = "Arbol AVL vacio inicializado."
        self.last_step_explanation = "Listo para ejecutar operaciones sobre el arbol AVL."
        self.last_rotation_type = RotationType.NONE
        self.startup_frame = None
        self.exit_overlay = None
        self.workspace_built = False

        self._drag_active = False
        self._drag_moved = False
        self._drag_last_x = 0.0
        self._drag_last_y = 0.0
        self._crud_widgets = []

        self.top_frame = None
        self.entry_value = None
        self.lbl_file = None
        self.btn_delete = None
        self.btn_search = None
        self.btn_modify = None
        self.btn_query = None
        self.btn_deact_node = None
        self.btn_deact_sub = None
        self.btn_react_node = None
        self.btn_react_sub = None
        self.switch_step_mode = None
        self.btn_pause_resume = None
        self.btn_step_prev = None
        self.btn_step_next = None
        self.btn_skip_end = None
        self.slider_speed = None
        self.lbl_speed = None
        self.lbl_zoom = None
        self.canvas_frame = None
        self.canvas = None
        self.bottom_frame = None
        self.lbl_stats = None
        self.lbl_preorder = None
        self.lbl_inorder = None
        self.lbl_postorder = None
        self.lbl_feedback = None
        self.lbl_inspector = None

        self.protocol("WM_DELETE_WINDOW", self._on_exit_app)
        self.bind("<Escape>", self._on_global_escape)
        self.bind("<space>", self._on_global_space)
        self.bind("<Return>", self._on_global_return)
        self.bind("<Key-f>", self._on_global_f)
        self.bind("<Key-F>", self._on_global_f)

        if skip_startup:
            self._build_workspace()
            self._refresh_view()
        else:
            self._show_startup_screen()
            self.after(20, self._maximize_window)

    def _maximize_window(self):
        try:
            self.state("zoomed")
        except tk.TclError:
            pass

    def _on_closing(self):
        if self.exit_after_id is not None:
            self.after_cancel(self.exit_after_id)
            self.exit_after_id = None
        if self.resize_after_id is not None:
            self.after_cancel(self.resize_after_id)
            self.resize_after_id = None
        self._close_active_popup()
        self.anim_controller.cancel()
        self.destroy()

    def get_canvas_dimensions(self):
        w = 960
        h = 440
        if self.canvas is not None:
            cw = self.canvas.winfo_width()
            ch = self.canvas.winfo_height()
            if cw >= 10:
                w = cw
            if ch >= 10:
                h = ch
        return w, h

    def _show_startup_screen(self):
        self.startup_frame = ctk.CTkFrame(
            self,
            fg_color=("#FFFFFF", "#1E293B"),
            corner_radius=16,
            border_width=1,
            border_color=("#D0D7DE", "#334155"),
        )
        self.startup_frame.place(relx=0.5, rely=0.5, anchor="center")

        ctk.CTkLabel(
            self.startup_frame,
            text="Programa de Aprendizaje de Arboles AVL (PAA)",
            font=ctk.CTkFont(family="Segoe UI", size=22, weight="bold"),
            text_color=("#1F2937", "#F8FAFC"),
        ).pack(padx=40, pady=(32, 8))

        ctk.CTkLabel(
            self.startup_frame,
            text="Version de Escritorio",
            font=ctk.CTkFont(family="Segoe UI", size=13),
            text_color=("#4B5563", "#CBD5E1"),
        ).pack(padx=40, pady=(0, 24))

        ctk.CTkButton(
            self.startup_frame,
            text="Iniciar con arbol AVL vacio",
            width=280,
            height=40,
            font=ctk.CTkFont(family="Segoe UI", size=14, weight="bold"),
            command=self._start_empty,
        ).pack(padx=40, pady=6)

        ctk.CTkButton(
            self.startup_frame,
            text="Cargar arbol AVL desde archivo (.json)",
            width=280,
            height=40,
            fg_color="#0F766E",
            hover_color="#0D9488",
            font=ctk.CTkFont(family="Segoe UI", size=14, weight="bold"),
            command=self._start_load_json,
        ).pack(padx=40, pady=6)

        ctk.CTkButton(
            self.startup_frame,
            text="Salir del programa",
            width=280,
            height=38,
            fg_color=("#E5E7EB", "#334155"),
            hover_color=("#D1D5DB", "#475569"),
            text_color=("#111827", "#F8FAFC"),
            font=ctk.CTkFont(family="Segoe UI", size=13),
            command=self._on_exit_app,
        ).pack(padx=40, pady=(6, 32))

    def _start_empty(self):
        self.tree.clear()
        self.current_file = ""
        self.last_status_message = "Arbol AVL vacio inicializado correctamente."
        self.last_step_explanation = "Use la barra superior para insertar o cargar datos."
        if self.startup_frame is not None:
            self.startup_frame.destroy()
            self.startup_frame = None
        self._build_workspace()
        self._refresh_view()

    def _start_load_json(self):
        filepath = filedialog.askopenfilename(
            title="Seleccionar archivo JSON de arbol AVL",
            initialdir=APP_DIR,
            filetypes=[("Archivos JSON", "*.json")],
        )
        if filepath != "":
            ok, err = JsonPersistence.load_from_file(self.tree, filepath)
            if ok:
                self.current_file = filepath
                self.last_status_message = "Arbol cargado desde: " + os.path.basename(filepath)
                self.last_step_explanation = "Carga estructural y validacion AVL completadas."
                if self.startup_frame is not None:
                    self.startup_frame.destroy()
                    self.startup_frame = None
                self._build_workspace()
                self._refresh_view()
            else:
                messagebox.showerror("Error al cargar JSON", err)

    def _build_workspace(self):
        if not self.workspace_built:
            self.workspace_built = True

            # Barra superior de controles (siempre arriba del Canvas)
            self.top_frame = ctk.CTkFrame(
                self,
                fg_color=("#FFFFFF", "#1E293B"),
                corner_radius=12,
                border_width=1,
                border_color=("#D8DEE6", "#334155"),
            )
            self.top_frame.pack(side="top", fill="x", padx=12, pady=(10, 6))

            row1 = ctk.CTkFrame(self.top_frame, fg_color="transparent")
            row1.pack(fill="x", padx=10, pady=(8, 4))

            ctk.CTkLabel(
                row1,
                text="PAA - Arboles AVL",
                font=ctk.CTkFont(family="Segoe UI", size=16, weight="bold"),
                text_color=("#111827", "#F8FAFC"),
            ).pack(side="left", padx=(4, 12))

            self.lbl_file = ctk.CTkLabel(
                row1,
                text="Archivo: [Sin archivo]",
                font=ctk.CTkFont(family="Segoe UI", size=11),
                text_color=("#4B5563", "#CBD5E1"),
            )
            self.lbl_file.pack(side="left", padx=(0, 14))

            ctk.CTkLabel(
                row1,
                text="Ingresar valor:",
                font=ctk.CTkFont(family="Segoe UI", size=12, weight="bold"),
                text_color=("#1F2937", "#E2E8F0"),
            ).pack(side="left", padx=(4, 6))

            self._crud_widgets = []

            self.entry_value = ctk.CTkEntry(
                row1, width=130, height=30, placeholder_text="Ej. 45 o 3.14 (Enter)"
            )
            self.entry_value.pack(side="left", padx=(0, 8))
            self.entry_value.bind("<Return>", self._on_insert_event)
            self._crud_widgets.append(self.entry_value)

            b_ins = ctk.CTkButton(
                row1, text="Insertar", width=84, height=30, command=self._on_insert
            )
            b_ins.pack(side="left", padx=3)
            self._crud_widgets.append(b_ins)

            self.btn_delete = ctk.CTkButton(
                row1,
                text="Eliminar",
                width=84,
                height=30,
                fg_color="#B91C1C",
                hover_color="#DC2626",
                command=self._on_delete,
            )
            self.btn_delete.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_delete)

            self.btn_search = ctk.CTkButton(
                row1,
                text="Buscar",
                width=80,
                height=30,
                fg_color="#0369A1",
                hover_color="#0284C7",
                command=self._on_search,
            )
            self.btn_search.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_search)

            self.btn_modify = ctk.CTkButton(
                row1,
                text="Modificar",
                width=88,
                height=30,
                fg_color="#6D28D9",
                hover_color="#7C3AED",
                command=self._on_modify,
            )
            self.btn_modify.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_modify)

            self.btn_query = ctk.CTkButton(
                row1,
                text="Consultar",
                width=88,
                height=30,
                fg_color="#0F766E",
                hover_color="#0D9488",
                command=self._on_query,
            )
            self.btn_query.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_query)

            ctk.CTkButton(
                row1,
                text="Cerrar App",
                width=96,
                height=30,
                fg_color="#991B1B",
                hover_color="#B91C1C",
                command=self._on_exit_app,
            ).pack(side="right", padx=3)

            row2 = ctk.CTkFrame(self.top_frame, fg_color="transparent")
            row2.pack(fill="x", padx=10, pady=(2, 4))

            self.btn_deact_node = ctk.CTkButton(
                row2,
                text="Desact. Nodo",
                width=102,
                height=28,
                fg_color="#475569",
                hover_color="#334155",
                command=self._on_deactivate_node,
            )
            self.btn_deact_node.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_deact_node)

            self.btn_deact_sub = ctk.CTkButton(
                row2,
                text="Desact. Subarbol",
                width=120,
                height=28,
                fg_color="#475569",
                hover_color="#334155",
                command=self._on_deactivate_subtree,
            )
            self.btn_deact_sub.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_deact_sub)

            self.btn_react_node = ctk.CTkButton(
                row2,
                text="React. Nodo",
                width=100,
                height=28,
                fg_color="#15803D",
                hover_color="#16A34A",
                command=self._on_reactivate_node,
            )
            self.btn_react_node.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_react_node)

            self.btn_react_sub = ctk.CTkButton(
                row2,
                text="React. Subarbol",
                width=118,
                height=28,
                fg_color="#15803D",
                hover_color="#16A34A",
                command=self._on_reactivate_subtree,
            )
            self.btn_react_sub.pack(side="left", padx=3)
            self._crud_widgets.append(self.btn_react_sub)

            b_ld = ctk.CTkButton(
                row2,
                text="Cargar .json",
                width=96,
                height=28,
                fg_color="#1D4ED8",
                hover_color="#2563EB",
                command=self._on_load_file,
            )
            b_ld.pack(side="left", padx=(14, 3))
            self._crud_widgets.append(b_ld)

            b_sv = ctk.CTkButton(
                row2,
                text="Guardar .json",
                width=102,
                height=28,
                fg_color="#1D4ED8",
                hover_color="#2563EB",
                command=self._on_save_file,
            )
            b_sv.pack(side="left", padx=3)
            self._crud_widgets.append(b_sv)

            b_cl = ctk.CTkButton(
                row2,
                text="Limpiar",
                width=78,
                height=28,
                fg_color="#D97706",
                hover_color="#F59E0B",
                command=self._on_clear_tree,
            )
            b_cl.pack(side="left", padx=3)
            self._crud_widgets.append(b_cl)

            ctk.CTkButton(
                row2,
                text="Variables E/S",
                width=104,
                height=28,
                fg_color=("#0F172A", "#334155"),
                hover_color=("#334155", "#475569"),
                command=self._show_variables_modal,
            ).pack(side="right", padx=3)

            ctk.CTkButton(
                row2,
                text="Configuracion",
                width=108,
                height=28,
                fg_color=("#475569", "#475569"),
                hover_color=("#334155", "#64748B"),
                command=self._show_settings_modal,
            ).pack(side="right", padx=3)

            # Fila 3: Controles de animacion paso a paso y camara (zoom/centrar/ajustar)
            row3 = ctk.CTkFrame(
                self.top_frame, fg_color=("#F8FAFC", "#0F172A"), corner_radius=8
            )
            row3.pack(fill="x", padx=10, pady=(2, 8))

            self.switch_step_mode = ctk.CTkSwitch(
                row3,
                text="Modo Pasos",
                command=self._on_toggle_step_mode,
                font=ctk.CTkFont(family="Segoe UI", size=11, weight="bold"),
            )
            if self.step_by_step_mode:
                self.switch_step_mode.select()
            else:
                self.switch_step_mode.deselect()
            self.switch_step_mode.pack(side="left", padx=(8, 10), pady=4)

            self.btn_pause_resume = ctk.CTkButton(
                row3,
                text="Pausar",
                width=82,
                height=26,
                state="disabled",
                fg_color="#0284C7",
                hover_color="#0369A1",
                command=self._on_pause_resume,
            )
            self.btn_pause_resume.pack(side="left", padx=3, pady=4)

            self.btn_step_prev = ctk.CTkButton(
                row3,
                text="Paso anterior",
                width=102,
                height=26,
                state="disabled",
                fg_color="#4F46E5",
                hover_color="#4338CA",
                command=self._on_step_backward,
            )
            self.btn_step_prev.pack(side="left", padx=3, pady=4)

            self.btn_step_next = ctk.CTkButton(
                row3,
                text="Siguiente paso",
                width=108,
                height=26,
                state="disabled",
                fg_color="#4F46E5",
                hover_color="#4338CA",
                command=self._on_step_forward,
            )
            self.btn_step_next.pack(side="left", padx=3, pady=4)

            self.btn_skip_end = ctk.CTkButton(
                row3,
                text="Saltar al final",
                width=100,
                height=26,
                state="disabled",
                fg_color="#64748B",
                hover_color="#475569",
                command=self._on_skip_to_end,
            )
            self.btn_skip_end.pack(side="left", padx=3, pady=4)

            ctk.CTkLabel(
                row3,
                text="Velocidad:",
                font=ctk.CTkFont(family="Segoe UI", size=11, weight="bold"),
                text_color=("#334155", "#CBD5E1"),
            ).pack(side="left", padx=(12, 4), pady=4)

            self.slider_speed = ctk.CTkSlider(
                row3,
                from_=0.5,
                to=2.5,
                number_of_steps=8,
                width=110,
                command=self._on_speed_change,
            )
            self.slider_speed.set(self.app_config["speed_multiplier"])
            self.slider_speed.pack(side="left", padx=(0, 4), pady=4)

            self.lbl_speed = ctk.CTkLabel(
                row3,
                text=format(self.app_config["speed_multiplier"], ".1f") + "x",
                font=ctk.CTkFont(family="Consolas", size=11),
                text_color=("#334155", "#CBD5E1"),
                width=36,
            )
            self.lbl_speed.pack(side="left", padx=(0, 10), pady=4)

            self.lbl_zoom = ctk.CTkLabel(
                row3,
                text="Zoom: 100%",
                font=ctk.CTkFont(family="Consolas", size=11),
                text_color=("#334155", "#CBD5E1"),
            )
            self.lbl_zoom.pack(side="right", padx=(6, 10), pady=4)

            ctk.CTkButton(
                row3,
                text="Ajustar a pantalla",
                width=120,
                height=26,
                fg_color="#0F766E",
                hover_color="#0D9488",
                command=self.fit_to_view,
            ).pack(side="right", padx=3, pady=4)

            ctk.CTkButton(
                row3,
                text="Centrar",
                width=74,
                height=26,
                fg_color="#334155",
                hover_color="#1E293B",
                command=self.center_view,
            ).pack(side="right", padx=3, pady=4)

            # Lienzo central amplio con tk.Canvas
            self.canvas_frame = ctk.CTkFrame(
                self,
                fg_color=("#FFFFFF", "#111827"),
                corner_radius=12,
                border_width=1,
                border_color=("#D8DEE6", "#334155"),
            )
            self.canvas_frame.pack(side="top", fill="both", expand=True, padx=12, pady=4)

            self.canvas = tk.Canvas(
                self.canvas_frame, bg="#FFFFFF", highlightthickness=0, cursor="hand2"
            )
            self.canvas.pack(fill="both", expand=True, padx=6, pady=6)
            self._apply_canvas_theme()
            self.canvas.bind("<Configure>", self._on_canvas_configure)
            self.canvas.bind("<ButtonPress-1>", self._on_drag_start)
            self.canvas.bind("<B1-Motion>", self._on_drag_move)
            self.canvas.bind("<ButtonRelease-1>", self._on_drag_end)
            self.canvas.bind("<MouseWheel>", self._on_mouse_wheel)
            self.canvas.bind("<Button-4>", self._on_mouse_wheel)
            self.canvas.bind("<Button-5>", self._on_mouse_wheel)

            # Panel inferior compacto siempre visible (Recorridos, Estadisticas, Feedback e Inspector)
            self.bottom_frame = ctk.CTkFrame(
                self,
                fg_color=("#FFFFFF", "#1E293B"),
                corner_radius=12,
                border_width=1,
                border_color=("#D8DEE6", "#334155"),
            )
            self.bottom_frame.pack(side="bottom", fill="x", padx=12, pady=(4, 10))

            left_info = ctk.CTkFrame(self.bottom_frame, fg_color="transparent")
            left_info.pack(side="left", fill="both", expand=True, padx=12, pady=8)

            self.lbl_stats = ctk.CTkLabel(
                left_info,
                text="Nodos: 0 | Activos: 0 | Inactivos: 0 | Altura: 0 | Equilibrio AVL: OK",
                font=ctk.CTkFont(family="Segoe UI", size=12, weight="bold"),
                text_color=("#0F172A", "#F8FAFC"),
                anchor="w",
            )
            self.lbl_stats.pack(fill="x", pady=(0, 3))

            self.lbl_preorder = ctk.CTkLabel(
                left_info,
                text="Preorden: []",
                font=ctk.CTkFont(family="Consolas", size=12),
                text_color=("#1E3A8A", "#93C5FD"),
                anchor="w",
            )
            self.lbl_preorder.pack(fill="x")

            self.lbl_inorder = ctk.CTkLabel(
                left_info,
                text="Inorden: []",
                font=ctk.CTkFont(family="Consolas", size=12),
                text_color=("#166534", "#86EFAC"),
                anchor="w",
            )
            self.lbl_inorder.pack(fill="x")

            self.lbl_postorder = ctk.CTkLabel(
                left_info,
                text="Postorden: []",
                font=ctk.CTkFont(family="Consolas", size=12),
                text_color=("#7C2D12", "#FDBA74"),
                anchor="w",
            )
            self.lbl_postorder.pack(fill="x")

            right_info = ctk.CTkFrame(
                self.bottom_frame,
                fg_color=("#F8FAFC", "#0F172A"),
                corner_radius=8,
                border_width=1,
                border_color=("#E2E8F0", "#334155"),
            )
            right_info.pack(side="right", fill="y", padx=12, pady=8)

            self.lbl_feedback = ctk.CTkLabel(
                right_info,
                text="Estado: Listo",
                font=ctk.CTkFont(family="Segoe UI", size=12, weight="bold"),
                text_color=("#1F2937", "#F1F5F9"),
                width=430,
                wraplength=420,
                justify="left",
                anchor="w",
            )
            self.lbl_feedback.pack(fill="x", padx=10, pady=(6, 2))

            self.lbl_inspector = ctk.CTkLabel(
                right_info,
                text="Inspector: Haga clic sobre un nodo o use Consultar para ver todos sus detalles.",
                font=ctk.CTkFont(family="Segoe UI", size=11),
                text_color=("#475569", "#CBD5E1"),
                width=430,
                wraplength=420,
                justify="left",
                anchor="w",
            )
            self.lbl_inspector.pack(fill="x", padx=10, pady=(2, 6))

    def _on_canvas_configure(self, _event):
        if self.resize_after_id is not None:
            self.after_cancel(self.resize_after_id)
        self.resize_after_id = self.after(50, self._on_debounced_resize)

    def _on_debounced_resize(self):
        self.resize_after_id = None
        if not self.camera.manual_view and len(self.current_world_coords) > 0:
            w, h = self.get_canvas_dimensions()
            self.camera.fit_to_coords(
                self.current_world_coords, w, h, self.layout_engine.base_radius
            )
        self.render_world_coords(self.current_world_coords)

    def _on_drag_start(self, event):
        self._drag_active = True
        self._drag_moved = False
        self._drag_last_x = float(event.x)
        self._drag_last_y = float(event.y)

    def _on_drag_move(self, event):
        if self._drag_active:
            dx = float(event.x) - self._drag_last_x
            dy = float(event.y) - self._drag_last_y
            if abs(dx) > 2.0 or abs(dy) > 2.0:
                self._drag_moved = True
            if self._drag_moved:
                self.camera.pan_by(dx, dy)
                self._drag_last_x = float(event.x)
                self._drag_last_y = float(event.y)
                self.render_world_coords(self.current_world_coords)

    def _on_drag_end(self, event):
        was_moved = self._drag_moved
        self._drag_active = False
        self._drag_moved = False
        if not was_moved:
            self._on_canvas_click(event)

    def _on_mouse_wheel(self, event):
        factor = 1.0
        if hasattr(event, "delta") and event.delta != 0:
            if event.delta > 0:
                factor = 1.12
            else:
                factor = 1.0 / 1.12
        elif hasattr(event, "num"):
            if event.num == 4:
                factor = 1.12
            elif event.num == 5:
                factor = 1.0 / 1.12

        if factor != 1.0:
            self.camera.zoom_at(float(event.x), float(event.y), factor)
            self._update_zoom_label()
            self.render_world_coords(self.current_world_coords)

    def _update_zoom_label(self):
        if self.lbl_zoom is not None:
            pct = int(round(self.camera.zoom * 100.0))
            self.lbl_zoom.configure(text="Zoom: " + str(pct) + "%")

    def center_view(self):
        if len(self.current_world_coords) > 0:
            w, h = self.get_canvas_dimensions()
            self.camera.center_to_coords(self.current_world_coords, w, h)
            self.render_world_coords(self.current_world_coords)

    def fit_to_view(self):
        if len(self.current_snapshot) > 0:
            if self.canvas is not None:
                self.canvas.update_idletasks()
            w, h = self.get_canvas_dimensions()
            self.current_world_coords = self.layout_engine.compute_layout(
                self.current_snapshot, w, h
            )
            self.camera.fit_to_coords(
                self.current_world_coords, w, h, self.layout_engine.base_radius
            )
            self._update_zoom_label()
            self.render_world_coords(self.current_world_coords)

    def set_controls_locked(self, locked):
        state_str = "normal"
        if locked:
            state_str = "disabled"
        for widget in self._crud_widgets:
            widget.configure(state=state_str)
        if locked and self.canvas is not None:
            self.canvas.focus_set()
        self.update_playback_buttons()

    def update_playback_buttons(self):
        anim = self.anim_controller.is_animating()
        if self.btn_pause_resume is not None:
            if not anim:
                self.btn_pause_resume.configure(state="disabled", text="Pausar")
            elif self.anim_controller.state == PlaybackState.PAUSED:
                self.btn_pause_resume.configure(state="normal", text="Reanudar")
            else:
                self.btn_pause_resume.configure(state="normal", text="Pausar")

        if self.btn_step_prev is not None:
            if anim and self.anim_controller.step_index > 0:
                self.btn_step_prev.configure(state="normal")
            else:
                self.btn_step_prev.configure(state="disabled")

        if self.btn_step_next is not None:
            if anim:
                self.btn_step_next.configure(state="normal")
            else:
                self.btn_step_next.configure(state="disabled")

        if self.btn_skip_end is not None:
            if anim:
                self.btn_skip_end.configure(state="normal")
            else:
                self.btn_skip_end.configure(state="disabled")

    def update_step_banner(self, step, total_steps):
        if self.lbl_feedback is not None:
            self.lbl_feedback.configure(
                text="Paso "
                + str(step.step_index)
                + "/"
                + str(total_steps)
                + " ["
                + step.action_title
                + "] | Rotacion: "
                + step.rotation_type
            )
        if self.lbl_inspector is not None:
            self.lbl_inspector.configure(text=step.explanation)

    def on_animation_finished(self, report):
        if report is not None:
            self.last_status_message = report.message
            self.last_rotation_type = RotationType.NONE
            for st in report.steps:
                if st.rotation_type != RotationType.NONE:
                    self.last_rotation_type = st.rotation_type
            if len(report.steps) > 0:
                last_st = report.steps[len(report.steps) - 1]
                self.last_step_explanation = last_st.explanation
                self._refresh_view(snapshot_override=last_st.nodes)
            else:
                self._refresh_view()
        else:
            self._refresh_view()

    def _on_toggle_step_mode(self):
        if self.switch_step_mode is not None:
            self.step_by_step_mode = bool(self.switch_step_mode.get() == 1)
            self.app_config["step_by_step_mode"] = self.step_by_step_mode
            save_app_config(self.app_config)

    def _on_pause_resume(self):
        if self.anim_controller.state == PlaybackState.PAUSED:
            self.anim_controller.resume_playback()
        elif self.anim_controller.state == PlaybackState.PLAYING:
            self.anim_controller.pause_playback()

    def _on_step_backward(self):
        self.anim_controller.step_backward()

    def _on_step_forward(self):
        self.anim_controller.step_forward()

    def _on_skip_to_end(self):
        self.anim_controller.skip_to_end()

    def _on_speed_change(self, val):
        fval = float(val)
        self.anim_controller.set_speed(fval)
        self.app_config["speed_multiplier"] = fval
        save_app_config(self.app_config)
        if self.lbl_speed is not None:
            self.lbl_speed.configure(text=format(fval, ".1f") + "x")

    def _on_canvas_click(self, event):
        clicked_id = -1
        best_dist_sq = 1e18
        for nid in self.current_coords:
            c = self.current_coords[nid]
            dx = float(event.x) - c.screen_x
            dy = float(event.y) - c.screen_y
            dist_sq = (dx * dx) + (dy * dy)
            if dist_sq <= (c.radius * c.radius) and dist_sq < best_dist_sq:
                best_dist_sq = dist_sq
                clicked_id = nid

        if clicked_id != -1:
            self.selected_node_id = clicked_id
            c = self.current_coords[clicked_id]
            q = self.tree.query_node(c.value)
            if q.found:
                self._update_inspector_text(q)
            self.render_world_coords(self.current_world_coords)

    def _update_inspector_text(self, q):
        if q.found:
            state_str = "Activo"
            if not q.active:
                state_str = "Inactivo"
            elif q.blocked_by_ancestor:
                state_str = "Activo (bloqueado por ancestro)"

            parent_str = "Ninguno"
            if q.has_parent:
                parent_str = format_for_storage(q.parent_value)
            left_str = "Ninguno"
            if q.has_left:
                left_str = format_for_storage(q.left_value)
            right_str = "Ninguno"
            if q.has_right:
                right_str = format_for_storage(q.right_value)

            info = (
                "Detalle del nodo -> Nro.="
                + str(q.node_id)
                + " | Valor exacto="
                + format_for_storage(q.value)
                + " | Altura="
                + str(q.height)
                + " | FE="
                + str(q.balance_factor)
                + " | Nivel="
                + str(q.depth)
                + " | Estado="
                + state_str
                + " | Padre="
                + parent_str
                + " | Izq="
                + left_str
                + " | Der="
                + right_str
            )
            if self.lbl_inspector is not None:
                self.lbl_inspector.configure(text=info)

    def _format_traversal(self, name, values):
        parts = []
        for v in values:
            parts.append(format_for_display(v))
        joined = ", ".join(parts)
        text = name + ": [" + joined + "]"
        if len(text) > 105:
            text = text[:102] + "...]"
        return text

    def _refresh_view(self, snapshot_override=None):
        if snapshot_override is not None:
            self.current_snapshot = snapshot_override
        else:
            self.current_snapshot = self.tree.capture_snapshot()

        stats = self.tree.get_stats()
        eq_txt = "OK"
        if not stats.is_balanced:
            eq_txt = "DESEQUILIBRADO"

        if self.lbl_file is not None:
            if self.current_file == "":
                self.lbl_file.configure(text="Archivo: [Sin archivo]")
            else:
                self.lbl_file.configure(text="Archivo: " + os.path.basename(self.current_file))

        if self.lbl_stats is not None:
            self.lbl_stats.configure(
                text="Nodos: "
                + str(stats.total_nodes)
                + " | Activos: "
                + str(stats.active_nodes)
                + " | Inactivos: "
                + str(stats.inactive_nodes)
                + " | Altura: "
                + str(stats.height)
                + " | Equilibrio AVL: "
                + eq_txt
            )

        if self.lbl_preorder is not None:
            self.lbl_preorder.configure(
                text=self._format_traversal("Preorden", self.tree.preorder())
            )
        if self.lbl_inorder is not None:
            self.lbl_inorder.configure(
                text=self._format_traversal("Inorden", self.tree.inorder())
            )
        if self.lbl_postorder is not None:
            self.lbl_postorder.configure(
                text=self._format_traversal("Postorden", self.tree.postorder())
            )
        if self.lbl_feedback is not None:
            self.lbl_feedback.configure(
                text="Estado: " + self.last_status_message + " | Rotacion: " + self.last_rotation_type
            )

        self._render_current_snapshot()

    def _is_dark_mode(self):
        dark = False
        if self.theme_mode == "dark":
            dark = True
        elif self.theme_mode == "light":
            dark = False
        else:
            sys_theme = darkdetect.theme()
            if sys_theme is not None:
                dark = sys_theme.lower() == "dark"
            else:
                dark = ctk.get_appearance_mode() == "Dark"
        return dark

    def _apply_canvas_theme(self):
        if self.canvas is not None:
            if self._is_dark_mode():
                self.canvas.configure(bg="#111827")
            else:
                self.canvas.configure(bg="#FFFFFF")

    def _refresh_theme_visuals(self):
        self._apply_canvas_theme()
        self.render_world_coords(self.current_world_coords)

    def _node_colors(self, coord):
        dark = self._is_dark_mode()
        if dark:
            fill = "#1E3A8A"
            outline = "#60A5FA"
            text_col = "#F8FAFC"
        else:
            fill = "#EFF6FF"
            outline = "#2563EB"
            text_col = "#1E293B"
        dash_pat = None
        border_w = 2

        if coord.highlight == NodeHighlight.TARGET:
            if dark:
                fill = "#14532D"
                outline = "#4ADE80"
            else:
                fill = "#DCFCE7"
                outline = "#16A34A"
            border_w = 3
        elif coord.highlight == NodeHighlight.UNBALANCED:
            if dark:
                fill = "#7F1D1D"
                outline = "#F87171"
            else:
                fill = "#FEE2E2"
                outline = "#DC2626"
            border_w = 3
        elif coord.highlight == NodeHighlight.PIVOT:
            if dark:
                fill = "#78350F"
                outline = "#FBBF24"
            else:
                fill = "#FEF3C7"
                outline = "#D97706"
            border_w = 3
        elif coord.highlight == NodeHighlight.VISIT:
            if dark:
                fill = "#0C4A6E"
                outline = "#38BDF8"
            else:
                fill = "#E0F2FE"
                outline = "#0284C7"
            border_w = 3
        elif not coord.active:
            if dark:
                fill = "#374151"
                outline = "#9CA3AF"
                text_col = "#D1D5DB"
            else:
                fill = "#E5E7EB"
                outline = "#6B7280"
                text_col = "#4B5563"
            dash_pat = (4, 3)
        elif coord.effectively_blocked:
            if dark:
                fill = "#1E3A8A"
                outline = "#F59E0B"
                text_col = "#F8FAFC"
            else:
                fill = "#EFF6FF"
                outline = "#D97706"
                text_col = "#1E293B"
            dash_pat = (3, 3)

        if coord.node_id == self.selected_node_id:
            if dark:
                outline = "#F8FAFC"
            else:
                outline = "#0F172A"
            border_w = 3

        return fill, outline, text_col, dash_pat, border_w

    def _render_current_snapshot(self):
        w, h = self.get_canvas_dimensions()
        if len(self.current_snapshot) == 0:
            self.current_world_coords = {}
            self.current_coords = {}
            self.render_world_coords({})
        else:
            self.current_world_coords = self.layout_engine.compute_layout(
                self.current_snapshot, w, h
            )
            if not self.camera.manual_view:
                self.camera.fit_to_coords(
                    self.current_world_coords, w, h, self.layout_engine.base_radius
                )
            self._update_zoom_label()
            self.render_world_coords(self.current_world_coords)

    def render_world_coords(self, world_coords):
        self.current_world_coords = world_coords
        if self.canvas is not None:
            self._apply_canvas_theme()
            self.canvas.delete("all")
            w, h = self.get_canvas_dimensions()
            dark = self._is_dark_mode()
            empty_col = "#64748B"
            edge_col = "#94A3B8"
            meta_col = "#475569"
            if dark:
                empty_col = "#94A3B8"
                edge_col = "#475569"
                meta_col = "#CBD5E1"

            if len(world_coords) == 0:
                self.current_coords = {}
                self.canvas.create_text(
                    float(w) / 2.0,
                    float(h) / 2.0,
                    text="Arbol AVL vacio.\nInserte un valor o cargue un archivo .json desde la barra superior.",
                    fill=empty_col,
                    font=("Segoe UI", 13),
                    justify="center",
                )
            else:
                self.current_coords = self.camera.apply_to_coords(
                    world_coords, self.layout_engine.base_radius
                )

                # Aristas primero
                for nid in self.current_coords:
                    c = self.current_coords[nid]
                    if c.left_id != -1 and c.left_id in self.current_coords:
                        lc = self.current_coords[c.left_id]
                        self.canvas.create_line(
                            c.screen_x,
                            c.screen_y,
                            lc.screen_x,
                            lc.screen_y,
                            fill=edge_col,
                            width=2,
                        )
                    if c.right_id != -1 and c.right_id in self.current_coords:
                        rc = self.current_coords[c.right_id]
                        self.canvas.create_line(
                            c.screen_x,
                            c.screen_y,
                            rc.screen_x,
                            rc.screen_y,
                            fill=edge_col,
                            width=2,
                        )

                # Nodos encima
                for nid in self.current_coords:
                    c = self.current_coords[nid]
                    fill, outline, text_col, dash_pat, bw = self._node_colors(c)
                    r = c.radius
                    if dash_pat is not None:
                        self.canvas.create_oval(
                            c.screen_x - r,
                            c.screen_y - r,
                            c.screen_x + r,
                            c.screen_y + r,
                            fill=fill,
                            outline=outline,
                            width=bw,
                            dash=dash_pat,
                        )
                    else:
                        self.canvas.create_oval(
                            c.screen_x - r,
                            c.screen_y - r,
                            c.screen_x + r,
                            c.screen_y + r,
                            fill=fill,
                            outline=outline,
                            width=bw,
                        )
                    self.canvas.create_text(
                        c.screen_x,
                        c.screen_y,
                        text=c.label,
                        fill=text_col,
                        font=("Segoe UI", c.font_size, "bold"),
                    )
                    meta = "h=" + str(c.height) + " FE=" + str(c.balance_factor)
                    if not c.active:
                        meta = meta + " [X]"
                    elif c.effectively_blocked:
                        meta = meta + " [Bloq]"
                    meta_font = int(round(8.0 * self.camera.zoom))
                    if meta_font < 7:
                        meta_font = 7
                    if meta_font > 12:
                        meta_font = 12
                    self.canvas.create_text(
                        c.screen_x,
                        c.screen_y + r + 10.0,
                        text=meta,
                        fill=meta_col,
                        font=("Segoe UI", meta_font),
                    )

    def _is_focus_in_entry(self):
        focused = self.focus_get()
        in_entry = False
        if focused is not None:
            cls_name = focused.winfo_class()
            if cls_name == "Entry" or cls_name == "TEntry":
                in_entry = True
        return in_entry

    def _on_global_escape(self, _event):
        if self.active_popup is not None:
            self._close_active_popup()
        elif self.anim_controller.state == PlaybackState.PLAYING:
            self.anim_controller.pause_playback()
        elif self.anim_controller.state == PlaybackState.PAUSED:
            self.anim_controller.step_backward()
        else:
            self.selected_node_id = -1
            self._refresh_view()

    def _on_global_space(self, _event):
        if self.anim_controller.is_animating():
            if self.anim_controller.state == PlaybackState.PAUSED:
                self.anim_controller.resume_playback()

    def _on_global_return(self, event):
        if self.anim_controller.is_animating():
            from_insert_entry = False
            if self.entry_value is not None:
                if event.widget is self.entry_value or event.widget is self.entry_value._entry:
                    from_insert_entry = True
            if not from_insert_entry:
                self.anim_controller.step_forward()

    def _on_global_f(self, _event):
        if self.anim_controller.is_animating():
            self.anim_controller.skip_to_end()

    def _read_primary_value(self):
        ok = False
        val = 0.0
        if self.entry_value is not None:
            raw = self.entry_value.get()
            parsed_ok, parsed_val, err = parse_numeric_input(raw)
            if parsed_ok:
                ok = True
                val = parsed_val
            else:
                self.last_status_message = err
                self._refresh_view()
        return ok, val

    def _get_selected_value_text(self):
        txt = ""
        if self.selected_node_id != -1 and self.selected_node_id in self.current_coords:
            txt = format_for_storage(self.current_coords[self.selected_node_id].value)
        return txt

    def _close_active_popup(self):
        if self.active_popup is not None:
            try:
                if self.active_popup.winfo_exists():
                    self.active_popup.destroy()
            except tk.TclError:
                pass
            self.active_popup = None

    def _open_mini_popup(self, anchor_widget, title_text, field_specs, on_submit):
        self._close_active_popup()
        pop = ctk.CTkToplevel(self)
        pop.title(title_text)
        pop.resizable(False, False)
        pop.transient(self)
        apply_window_icon(pop)
        self.active_popup = pop

        box = ctk.CTkFrame(
            pop,
            fg_color=("#FFFFFF", "#1E293B"),
            corner_radius=10,
            border_width=1,
            border_color=("#CBD5E1", "#475569"),
        )
        box.pack(fill="both", expand=True, padx=4, pady=4)

        ctk.CTkLabel(
            box,
            text=title_text,
            font=ctk.CTkFont(family="Segoe UI", size=12, weight="bold"),
            text_color=("#0F172A", "#F8FAFC"),
        ).pack(anchor="w", padx=12, pady=(8, 4))

        entries = []
        for label_txt, default_txt, placeholder_txt in field_specs:
            ctk.CTkLabel(
                box,
                text=label_txt,
                font=ctk.CTkFont(family="Segoe UI", size=11),
                text_color=("#334155", "#CBD5E1"),
            ).pack(anchor="w", padx=12, pady=(2, 1))
            ent = ctk.CTkEntry(box, width=210, height=28, placeholder_text=placeholder_txt)
            if default_txt != "":
                ent.insert(0, default_txt)
            ent.pack(padx=12, pady=(0, 4))
            entries.append(ent)

        err_lbl = ctk.CTkLabel(
            box,
            text="",
            font=ctk.CTkFont(family="Segoe UI", size=10),
            text_color=("#DC2626", "#FCA5A5"),
        )
        err_lbl.pack(anchor="w", padx=12)

        btn_row = ctk.CTkFrame(box, fg_color="transparent")
        btn_row.pack(fill="x", padx=12, pady=(4, 10))

        def _submit_action(_event=None):
            raw_values = []
            for e in entries:
                raw_values.append(e.get())
            ok_flag, msg_err = on_submit(raw_values)
            if ok_flag:
                self._close_active_popup()
            else:
                err_lbl.configure(text=msg_err)

        ctk.CTkButton(
            btn_row, text="Aplicar", width=95, height=28, command=_submit_action
        ).pack(side="left", padx=(0, 6))

        ctk.CTkButton(
            btn_row,
            text="Cancelar",
            width=95,
            height=28,
            fg_color=("#E2E8F0", "#334155"),
            hover_color=("#CBD5E1", "#475569"),
            text_color=("#0F172A", "#F8FAFC"),
            command=self._close_active_popup,
        ).pack(side="right")

        idx_ent = 0
        while idx_ent < len(entries):
            ent = entries[idx_ent]
            if idx_ent < len(entries) - 1:
                next_ent = entries[idx_ent + 1]
                ent.bind("<Return>", lambda _ev, nxt=next_ent: nxt.focus_set())
            else:
                ent.bind("<Return>", _submit_action)
            idx_ent = idx_ent + 1

        def _on_pop_escape(_ev=None):
            handled_back = False
            if len(entries) > 1:
                focused_w = pop.focus_get()
                if focused_w is entries[1] or focused_w is entries[1]._entry:
                    entries[0].focus_set()
                    entries[0].icursor(tk.END)
                    handled_back = True
            if not handled_back:
                self._close_active_popup()

        pop.bind("<Escape>", _on_pop_escape)

        pop.update_idletasks()
        pos_x = self.winfo_rootx() + 60
        pos_y = self.winfo_rooty() + 90
        if anchor_widget is not None:
            pos_x = anchor_widget.winfo_rootx()
            pos_y = anchor_widget.winfo_rooty() + anchor_widget.winfo_height() + 4
        pop_w = pop.winfo_reqwidth()
        pop_h = pop.winfo_reqheight()
        pop.geometry(str(pop_w) + "x" + str(pop_h) + "+" + str(pos_x) + "+" + str(pos_y))
        if len(entries) > 0:
            def _focus_first():
                if pop.winfo_exists():
                    pop.focus_force()
                    entries[0].focus_set()
                    entries[0].icursor(tk.END)
            pop.after(40, _focus_first)

    def _apply_report(self, report, prev_snapshot=None):
        if self.step_by_step_mode and len(report.steps) > 1:
            base_snap = []
            if prev_snapshot is not None:
                base_snap = prev_snapshot
            self.anim_controller.start_playback(report, base_snap)
        else:
            self.on_animation_finished(report)

    def _on_insert_event(self, _event):
        self._on_insert()

    def _on_insert(self):
        if not self.anim_controller.is_animating():
            ok, val = self._read_primary_value()
            if ok:
                prev_snap = self.tree.capture_snapshot()
                rep = self.tree.insert(val)
                if rep.success and self.entry_value is not None:
                    self.entry_value.delete(0, tk.END)
                self._apply_report(rep, prev_snap)

    def _on_delete(self):
        if not self.anim_controller.is_animating():
            def _do_delete(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    prev_snap = self.tree.capture_snapshot()
                    rep = self.tree.remove(val)
                    self._apply_report(rep, prev_snap)
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_delete,
                "Eliminar nodo",
                [("Valor a eliminar:", self._get_selected_value_text(), "Ej. 30")],
                _do_delete,
            )

    def _on_search(self):
        if not self.anim_controller.is_animating():
            def _do_search(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    prev_snap = self.tree.capture_snapshot()
                    rep = self.tree.search(val)
                    q = self.tree.query_node(val)
                    if q.found:
                        self.selected_node_id = q.node_id
                        self._update_inspector_text(q)
                    self._apply_report(rep, prev_snap)
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_search,
                "Buscar nodo",
                [("Valor a buscar:", self._get_selected_value_text(), "Ej. 30")],
                _do_search,
            )

    def _on_modify(self):
        if not self.anim_controller.is_animating():
            def _do_modify(vals):
                ok1, old_val, err1 = parse_numeric_input(vals[0])
                res_ok = False
                res_err = err1
                if ok1:
                    ok2, new_val, err2 = parse_numeric_input(vals[1])
                    if not ok2:
                        res_err = "Nuevo valor: " + err2
                    else:
                        prev_snap = self.tree.capture_snapshot()
                        rep = self.tree.modify(old_val, new_val)
                        self._apply_report(rep, prev_snap)
                        res_ok = True
                return res_ok, res_err

            self._open_mini_popup(
                self.btn_modify,
                "Modificar nodo",
                [
                    ("Valor original:", self._get_selected_value_text(), "Ej. 30"),
                    ("Valor nuevo:", "", "Ej. 42"),
                ],
                _do_modify,
            )

    def _on_query(self):
        if not self.anim_controller.is_animating():
            def _do_query(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    q = self.tree.query_node(val)
                    if not q.found:
                        self.last_status_message = "Consulta: valor " + format_for_display(val) + " no encontrado."
                    else:
                        self.selected_node_id = q.node_id
                        self._update_inspector_text(q)
                        self.last_status_message = "Consulta exitosa para " + format_for_display(val) + "."
                    self._refresh_view()
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_query,
                "Consultar nodo",
                [("Valor a consultar:", self._get_selected_value_text(), "Ej. 30")],
                _do_query,
            )

    def _on_deactivate_node(self):
        if not self.anim_controller.is_animating():
            def _do_op(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    prev_snap = self.tree.capture_snapshot()
                    rep = self.tree.deactivate_node(val)
                    self._apply_report(rep, prev_snap)
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_deact_node,
                "Desactivar nodo individual",
                [("Valor del nodo:", self._get_selected_value_text(), "Ej. 30")],
                _do_op,
            )

    def _on_deactivate_subtree(self):
        if not self.anim_controller.is_animating():
            def _do_op(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    prev_snap = self.tree.capture_snapshot()
                    rep = self.tree.deactivate_subtree(val)
                    self._apply_report(rep, prev_snap)
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_deact_sub,
                "Desactivar subarbol",
                [("Valor raiz del subarbol:", self._get_selected_value_text(), "Ej. 30")],
                _do_op,
            )

    def _on_reactivate_node(self):
        if not self.anim_controller.is_animating():
            def _do_op(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    prev_snap = self.tree.capture_snapshot()
                    rep = self.tree.reactivate_node(val)
                    self._apply_report(rep, prev_snap)
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_react_node,
                "Reactivar nodo individual",
                [("Valor del nodo:", self._get_selected_value_text(), "Ej. 30")],
                _do_op,
            )

    def _on_reactivate_subtree(self):
        if not self.anim_controller.is_animating():
            def _do_op(vals):
                ok, val, err = parse_numeric_input(vals[0])
                res_ok = False
                if ok:
                    prev_snap = self.tree.capture_snapshot()
                    rep = self.tree.reactivate_subtree(val)
                    self._apply_report(rep, prev_snap)
                    res_ok = True
                return res_ok, err

            self._open_mini_popup(
                self.btn_react_sub,
                "Reactivar subarbol",
                [("Valor raiz del subarbol:", self._get_selected_value_text(), "Ej. 30")],
                _do_op,
            )

    def _on_load_file(self):
        if not self.anim_controller.is_animating():
            self._close_active_popup()
            filepath = filedialog.askopenfilename(
                title="Cargar arbol AVL desde JSON",
                initialdir=APP_DIR,
                filetypes=[("Archivos JSON", "*.json")],
            )
            if filepath != "":
                ok, err = JsonPersistence.load_from_file(self.tree, filepath)
                if ok:
                    self.current_file = filepath
                    self.selected_node_id = -1
                    self.camera.manual_view = False
                    self.last_status_message = "Archivo cargado: " + os.path.basename(filepath)
                    self.last_rotation_type = RotationType.NONE
                    self._refresh_view()
                else:
                    messagebox.showerror("Error al cargar archivo", err)

    def _on_save_file(self):
        if not self.anim_controller.is_animating():
            self._close_active_popup()
            default_name = "datos_avl.json"
            if self.current_file != "":
                default_name = os.path.basename(self.current_file)
            filepath = filedialog.asksaveasfilename(
                title="Guardar arbol AVL en JSON",
                initialdir=APP_DIR,
                initialfile=default_name,
                defaultextension=".json",
                filetypes=[("Archivos JSON", "*.json")],
            )
            if filepath != "":
                ok, err = JsonPersistence.save_to_file(self.tree, filepath)
                if ok:
                    self.current_file = filepath
                    self.last_status_message = "Guardado en: " + os.path.basename(filepath)
                    self._refresh_view()
                else:
                    messagebox.showerror("Error al guardar archivo", err)

    def _on_clear_tree(self):
        if not self.anim_controller.is_animating():
            self._close_active_popup()
            confirmed = messagebox.askyesno(
                "Confirmar limpieza",
                "Esta seguro de que desea vaciar todo el arbol AVL? Esta accion no se puede deshacer.",
            )
            if confirmed:
                self.tree.clear()
                self.selected_node_id = -1
                self.camera.manual_view = False
                self.last_status_message = "Arbol AVL reiniciado a vacio."
                self.last_rotation_type = RotationType.NONE
                self._refresh_view()

    def _apply_theme_choice(self, label_choice):
        mode = "system"
        if label_choice == "Claro":
            mode = "light"
        elif label_choice == "Oscuro":
            mode = "dark"
        self.theme_mode = mode
        self.app_config["theme_mode"] = mode
        save_app_config(self.app_config)
        ctk.set_appearance_mode(mode)
        self._refresh_theme_visuals()
        self.after(60, self._refresh_theme_visuals)

    def _show_settings_modal(self):
        self._close_active_popup()
        win = ctk.CTkToplevel(self)
        win.title("Configuracion de Apariencia")
        win.geometry("420x210")
        win.resizable(False, False)
        apply_window_icon(win)
        win.grab_set()

        ctk.CTkLabel(
            win,
            text="Tema de la Aplicacion",
            font=ctk.CTkFont(family="Segoe UI", size=16, weight="bold"),
        ).pack(pady=(20, 6))

        ctk.CTkLabel(
            win,
            text="La preferencia se guarda automaticamente para futuros inicios.",
            font=ctk.CTkFont(family="Segoe UI", size=12),
            text_color=("#475569", "#CBD5E1"),
        ).pack(pady=(0, 14))

        current_lbl = "Sistema"
        if self.theme_mode == "light":
            current_lbl = "Claro"
        elif self.theme_mode == "dark":
            current_lbl = "Oscuro"

        seg = ctk.CTkSegmentedButton(
            win,
            values=["Sistema", "Claro", "Oscuro"],
            command=self._apply_theme_choice,
            width=300,
            height=34,
        )
        seg.set(current_lbl)
        seg.pack(pady=6)

        ctk.CTkButton(win, text="Cerrar", width=110, command=win.destroy).pack(pady=(18, 10))

    def _on_exit_app(self):
        self._close_active_popup()
        confirmed = messagebox.askyesno(
            "Confirmar salida",
            "Esta seguro de que desea cerrar la aplicacion?",
        )
        if confirmed:
            self.anim_controller.cancel()
            if self.resize_after_id is not None:
                self.after_cancel(self.resize_after_id)
                self.resize_after_id = None

            self.exit_overlay = ctk.CTkFrame(
                self,
                fg_color=("#FFFFFF", "#0F172A"),
                corner_radius=16,
                border_width=2,
                border_color=("#CBD5E1", "#334155"),
            )
            self.exit_overlay.place(relx=0.5, rely=0.5, anchor="center")

            ctk.CTkLabel(
                self.exit_overlay,
                text="Programa de Aprendizaje de Arboles AVL (PAA)",
                font=ctk.CTkFont(family="Segoe UI", size=18, weight="bold"),
                text_color=("#0F172A", "#F8FAFC"),
            ).pack(padx=44, pady=(28, 8))

            ctk.CTkLabel(
                self.exit_overlay,
                text="Saliendo del programa...",
                font=ctk.CTkFont(family="Segoe UI", size=14),
                text_color=("#334155", "#CBD5E1"),
            ).pack(padx=44, pady=(0, 16))

            bar = ctk.CTkProgressBar(self.exit_overlay, width=260, mode="indeterminate")
            bar.pack(padx=44, pady=(0, 28))
            bar.start()

            self.exit_after_id = self.after(1000, self._on_closing)

    def _show_variables_modal(self):
        win = ctk.CTkToplevel(self)
        win.title("Variables de Entrada y Salida del Modelo AVL")
        win.geometry("660x420")
        apply_window_icon(win)
        win.grab_set()

        txt = ctk.CTkTextbox(win, font=ctk.CTkFont(family="Consolas", size=12))
        txt.pack(fill="both", expand=True, padx=14, pady=14)
        content = (
            "DATOS DE ENTRADA DEL PROGRAMA:\n"
            "- Valor: numero entero o decimal para insertar, eliminar, buscar, consultar o desactivar.\n"
            "- Nuevo valor: numero con el que se reemplazara un nodo al modificarlo.\n"
            "- Operacion: Insertar, Eliminar, Buscar, Modificar, Desactivar/Reactivar (Nodo o Subarbol), Consultar o Limpiar.\n"
            "- Inicio y archivo (.json): elegir si empezar con arbol vacio o cargar desde un archivo.\n\n"
            "RESULTADOS MOSTRADOS (SALIDAS):\n"
            "- Estado de la operacion y explicacion paso a paso.\n"
            "- Animacion de pasos intermedios, tipo de giro (rotacion) y nodo con desequilibrio.\n"
            "- Arbol actualizado, total de nodos, activos, inactivos, altura y estado de equilibrio.\n"
            "- Recorridos siempre visibles: Preorden, Inorden y Postorden.\n"
            "- Archivo guardado (.json) que conserva la forma, orden y estado del arbol.\n"
        )
        txt.insert("1.0", content)
        txt.configure(state="disabled")


# ============================================================================
# BATERIA DE PRUEBAS ETAPA 8 Y ETAPA 9
# ============================================================================

def _assert_true(condition, label):
    if not condition:
        raise AssertionError("Fallo en prueba: " + label)


def run_stage8_tests():
    # PA-01: Arbol vacio
    t = AVLTree()
    st = t.get_stats()
    _assert_true(st.total_nodes == 0 and st.height == 0, "PA-01 stats vacio")
    _assert_true(t.inorder() == [] and t.preorder() == [] and t.postorder() == [], "PA-01 recorridos")
    _assert_true(not t.search(10).success, "PA-01 search vacio")
    _assert_true(not t.remove(10).success, "PA-01 remove vacio")

    # PA-02: Un solo nodo
    _assert_true(t.insert(50).success, "PA-02 insert 50")
    q = t.query_node(50)
    _assert_true(q.found and q.height == 1 and q.balance_factor == 0, "PA-02 query 50")
    _assert_true(t.remove(50).success and t.is_empty(), "PA-02 remove 50")

    # PA-03: Rotacion LL
    t.clear()
    for v in [30, 20, 10]:
        _assert_true(t.insert(v).success, "PA-03 insert")
    _assert_true(t.get_root().value == 20.0 and t.preorder() == [20.0, 10.0, 30.0], "PA-03 LL")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-03 invariants")

    # PA-04: Rotacion RR
    t.clear()
    for v in [10, 20, 30]:
        _assert_true(t.insert(v).success, "PA-04 insert")
    _assert_true(t.get_root().value == 20.0 and t.preorder() == [20.0, 10.0, 30.0], "PA-04 RR")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-04 invariants")

    # PA-05: Rotacion LR
    t.clear()
    for v in [30, 10, 20]:
        _assert_true(t.insert(v).success, "PA-05 insert")
    _assert_true(t.get_root().value == 20.0 and t.preorder() == [20.0, 10.0, 30.0], "PA-05 LR")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-05 invariants")

    # PA-06: Rotacion RL
    t.clear()
    for v in [10, 30, 20]:
        _assert_true(t.insert(v).success, "PA-06 insert")
    _assert_true(t.get_root().value == 20.0 and t.preorder() == [20.0, 10.0, 30.0], "PA-06 RL")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-06 invariants")

    # PA-07: Eliminacion de hoja
    _assert_true(t.remove(10).success, "PA-07 remove 10")
    _assert_true(t.get_root().balance_factor == -1 and t.get_root().height == 2, "PA-07 metrics")

    # PA-08: Eliminacion con 1 hijo
    t.clear()
    for v in [20, 10, 30, 5]:
        t.insert(v)
    _assert_true(t.remove(10).success and t.get_root().left.value == 5.0, "PA-08 1 hijo")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-08 invariants")

    # PA-09: Eliminacion con 2 hijos preservando id del sucesor inorden
    t.clear()
    for v in [20, 10, 30, 25, 40]:
        t.insert(v)
    succ_id_before = t.query_node(25).node_id
    _assert_true(t.remove(20).success, "PA-09 remove 20")
    _assert_true(t.get_root().value == 25.0 and t.get_root().id == succ_id_before, "PA-09 succ id")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-09 invariants")

    # PA-10: Eliminacion repetida de la raiz hasta vaciar
    while not t.is_empty():
        _assert_true(t.remove(t.get_root().value).success, "PA-10 remove root")
        inv_ok, _ = t.verify_avl_invariants()
        _assert_true(inv_ok, "PA-10 invariants")

    # PA-11: Rebalanceo tras eliminar
    t.clear()
    for v in [50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 5]:
        t.insert(v)
    for v in [80, 60, 70]:
        _assert_true(t.remove(v).success, "PA-11 remove")
        inv_ok, _ = t.verify_avl_invariants()
        _assert_true(inv_ok, "PA-11 invariants")

    # PA-12: Busquedas exitosa y fallida
    _assert_true(t.search(35).success, "PA-12 search found")
    _assert_true(not t.search(999).success, "PA-12 search missing")

    # PA-13: Modificacion de valores y rechazo de duplicados
    _assert_true(t.modify(5, 45).success, "PA-13 modify 5->45")
    _assert_true(t.query_node(45).found and not t.query_node(5).found, "PA-13 modified")
    _assert_true(not t.modify(45, 45).success, "PA-13 modify same value returns False")
    _assert_true(not t.modify(45, 30).success, "PA-13 dup active")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-13 invariants")

    # Inmutabilidad real de trazas (SnapshotNode, OperationStep, tuplas)
    rep_imm = t.insert(99)
    _assert_true(len(rep_imm.steps) > 0, "PA-13 immutability steps")
    _assert_true(isinstance(rep_imm.steps[0].nodes, tuple), "PA-13 step.nodes is tuple")
    imm_step_err = False
    try:
        rep_imm.steps[0].step_index = 999
    except AttributeError:
        imm_step_err = True
    _assert_true(imm_step_err, "PA-13 OperationStep is frozen")
    imm_node_err = False
    try:
        rep_imm.steps[0].nodes[0].value = -1.0
    except AttributeError:
        imm_node_err = True
    _assert_true(imm_node_err, "PA-13 SnapshotNode is frozen")
    t.remove(99)

    # PA-14: Valores negativos
    t.clear()
    for v in [-50, -100, -20, 0, -30]:
        _assert_true(t.insert(v).success, "PA-14 insert")
    _assert_true(t.inorder() == [-100.0, -50.0, -30.0, -20.0, 0.0], "PA-14 inorder")
    inv_ok, _ = t.verify_avl_invariants()
    _assert_true(inv_ok, "PA-14 invariants")

    # PA-15: Decimales IEEE-754 exactos y -0.0
    t.clear()
    _assert_true(t.insert(10.5).success, "PA-15 10.5")
    _assert_true(t.insert(10.123456789).success, "PA-15 high prec 1")
    _assert_true(t.insert(10.123456788).success, "PA-15 high prec 2")
    _assert_true(t.insert(-0.0).success, "PA-15 -0.0")
    _assert_true(not t.insert(0.0).success, "PA-15 dup 0.0")
    _assert_true(not t.insert(10.50).success, "PA-15 dup 10.50")
    ok_nan, _, _ = parse_numeric_input("NaN")
    ok_inf, _, _ = parse_numeric_input("inf")
    _assert_true(not ok_nan and not ok_inf, "PA-15 reject NaN/inf")
    _assert_true(not t.insert(10 ** 400).success, "PA-15 reject 10**400 without OverflowError")

    # PA-16: Duplicados contra inactivos
    t.clear()
    t.insert(25)
    t.deactivate_node(25)
    _assert_true(not t.insert(25).success, "PA-16 dup inactive")

    # PA-17: Desactivacion/Reactivacion 2 modalidades y bloqueo por ancestro
    t.clear()
    for v in [30, 20, 40, 10, 25]:
        t.insert(v)
    _assert_true(t.deactivate_node(20).success, "PA-17 deactivate 20")
    _assert_true(not t.query_node(20).active, "PA-17 20 inactive")
    _assert_true(t.query_node(10).active and t.query_node(10).blocked_by_ancestor, "PA-17 10 blocked")
    _assert_true(not t.remove(10).success, "PA-17 remove 10 blocked")
    _assert_true(not t.insert(15).success, "PA-17 insert under 20 blocked")
    # Reactivar 10 bajo ancestro inactivo 20
    _assert_true(t.deactivate_node(10).success, "PA-17 deactivate 10")
    _assert_true(t.reactivate_node(10).success, "PA-17 reactivate 10 under inactive 20")
    _assert_true(t.query_node(10).active and t.query_node(10).blocked_by_ancestor, "PA-17 10 active but blocked")
    _assert_true(not t.remove(10).success, "PA-17 still blocked")
    _assert_true(t.reactivate_node(20).success, "PA-17 reactivate 20")
    _assert_true(not t.query_node(10).blocked_by_ancestor, "PA-17 unblocked")

    # PA-17B: Reactivacion en cascada tras desactivacion individual previa
    t.clear()
    for v in [30, 20, 40]:
        t.insert(v)
    t.deactivate_node(20)
    t.deactivate_subtree(30)
    t.reactivate_subtree(30)
    _assert_true(
        t.query_node(30).active and t.query_node(20).active and t.query_node(40).active,
        "PA-17B all active after reactivate_subtree",
    )

    # PA-18: Persistencia estructural .json con huecos de id, next_id y rechazos
    t.clear()
    for v in [10, 20, 30, 40, 50, 3.141592653589793]:
        t.insert(v)
    t.remove(20)
    t.deactivate_node(40)
    orig_ids = {}
    for v in t.inorder():
        orig_ids[v] = t.query_node(v).node_id
    orig_next_id = t.get_next_node_id()

    tmp_dir = tempfile.gettempdir()
    valid_path = os.path.join(tmp_dir, "paa_stage8_valid.json")
    bad_path = os.path.join(tmp_dir, "paa_stage8_bad.json")

    save_ok, save_err = JsonPersistence.save_to_file(t, valid_path)
    _assert_true(save_ok, "PA-18 save: " + save_err)

    t2 = AVLTree()
    load_ok, load_err = JsonPersistence.load_from_file(t2, valid_path)
    _assert_true(load_ok, "PA-18 load: " + load_err)
    _assert_true(t2.get_next_node_id() == orig_next_id, "PA-18 next_id preserved")
    _assert_true(t2.inorder() == t.inorder(), "PA-18 inorder preserved")
    for v in t2.inorder():
        _assert_true(t2.query_node(v).node_id == orig_ids[v], "PA-18 id preserved")
    _assert_true(not t2.query_node(40).active, "PA-18 inactive preserved")
    _assert_true(t2.query_node(3.141592653589793).value == 3.141592653589793, "PA-18 exact float")

    _assert_true(not t2.insert(60).success, "PA-18 insert 60 blocked under inactive 40")
    _assert_true(t2.reactivate_node(40).success, "PA-18 reactivate 40")
    _assert_true(t2.insert(60).success, "PA-18 insert 60 after reactivate")
    _assert_true(t2.query_node(60).node_id >= orig_next_id, "PA-18 no id collision")

    # Casos de rechazo JSON
    bad_cases = [
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"nodes":[{"id":1,"value":true,"active":true,"left":null,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":2,"nodes":[{"id":1,"value":10,"active":true,"left":1,"right":null},{"id":2,"value":5,"active":true,"left":0,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"nodes":[{"id":1,"value":10,"active":true,"left":1,"right":null},{"id":1,"value":5,"active":true,"left":null,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":2,"nodes":[{"id":2,"value":10,"active":true,"left":null,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"nodes":[{"id":1,"value":10,"active":true,"left":1,"right":null},{"id":2,"value":20,"active":true,"left":null,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"nodes":[{"id":1,"value":30,"active":true,"left":1,"right":null},{"id":2,"value":20,"active":true,"left":2,"right":null},{"id":3,"value":10,"active":true,"left":null,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"nodes":[{"id":1,"value":' + str(10 ** 400) + ',"active":true,"left":null,"right":null}]}',
        '{"usuario":"ana","edad":20}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"extra_root":true,"nodes":[{"id":1,"value":10,"active":true,"left":null,"right":null}]}',
        '{"version":"1.0","format":"structural_indexed","root_index":0,"next_id":5,"nodes":[{"id":1,"value":10,"active":true,"left":null,"right":null,"ajeno":123}]}',
    ]
    for raw in bad_cases:
        with open(bad_path, "w", encoding="utf-8") as fh:
            fh.write(raw)
        ok_bad, _ = JsonPersistence.load_from_file(t2, bad_path)
        _assert_true(not ok_bad, "PA-18 reject invalid JSON")

    ok_ext, _ = JsonPersistence.load_from_file(t2, os.path.join(tmp_dir, "archivo_invalido.txt"))
    _assert_true(not ok_ext, "PA-18 reject non-.json extension")

    # Limpieza de archivos temporales
    if os.path.exists(valid_path):
        os.remove(valid_path)
    if os.path.exists(bad_path):
        os.remove(bad_path)

    print("[OK] Todas las pruebas de la Etapa 8 (Python PA-01 a PA-18) pasaron correctamente.")


def _verify_layout_no_overlap(coords_map, width, height, label):
    ids = list(coords_map.keys())
    for nid in ids:
        c = coords_map[nid]
        _assert_true(
            c.screen_x - c.radius >= 0.0 and c.screen_x + c.radius <= float(width),
            label + " x inside bounds",
        )
        _assert_true(
            c.screen_y - c.radius >= 0.0 and c.screen_y + c.radius <= float(height),
            label + " y inside bounds",
        )

    i = 0
    while i < len(ids):
        j = i + 1
        c1 = coords_map[ids[i]]
        while j < len(ids):
            c2 = coords_map[ids[j]]
            dx = c1.screen_x - c2.screen_x
            dy = c1.screen_y - c2.screen_y
            dist = math.sqrt((dx * dx) + (dy * dy))
            _assert_true(dist >= (c1.radius + c2.radius) * 0.85, label + " no overlap")
            j = j + 1
        i = i + 1


def run_stage9_tests():
    engine = TreeLayoutEngine()
    sizes = [(1280, 720), (960, 600), (1920, 1080)]
    counts = [3, 15, 31]

    for count in counts:
        t = AVLTree()
        k = 1
        while k <= count:
            if k == 2:
                t.insert(3.141592653589793)
            else:
                t.insert(float(k * 10))
            k = k + 1
        if count >= 15:
            t.deactivate_node(40.0)
        snap = t.capture_snapshot()
        for w, h in sizes:
            coords = engine.compute_layout(snap, w, h)
            _assert_true(len(coords) == count, "Stage9 layout count")
            _verify_layout_no_overlap(coords, w, h, "Stage9 n=" + str(count) + " " + str(w) + "x" + str(h))

    # Smoke test UI CustomTkinter + tk.Canvas
    app = AVLApp(skip_startup=True)
    app.withdraw()
    app.tree.insert(50.0)
    app.tree.insert(25.0)
    app.tree.insert(75.0)
    app._refresh_view()
    app.update()
    _assert_true(len(app.current_coords) == 3, "Stage9 UI rendered 3 nodes")
    _assert_true("50" in app.lbl_preorder.cget("text"), "Stage9 UI preorder visible")
    _assert_true("25" in app.lbl_inorder.cget("text"), "Stage9 UI inorder visible")
    _assert_true("75" in app.lbl_postorder.cget("text"), "Stage9 UI postorder visible")
    app.destroy()

    print("[OK] Todas las pruebas de la Etapa 9 (Layout + CustomTkinter GUI) pasaron correctamente.")


def run_stage10_tests():
    # 1. Pruebas de CanvasCamera (zoom centrado en puntero, pan, fit, center)
    cam = CanvasCamera()
    cam.zoom = 1.0
    cam.pan_x = 100.0
    cam.pan_y = 50.0
    wx_before, wy_before = cam.screen_to_world(320.0, 210.0)
    cam.zoom_at(320.0, 210.0, 1.5)
    wx_after, wy_after = cam.screen_to_world(320.0, 210.0)
    _assert_true(abs(wx_before - wx_after) < 1e-6 and abs(wy_before - wy_after) < 1e-6, "Stage10 zoom_at invariant")
    cam.pan_by(40.0, -25.0)
    _assert_true(cam.manual_view, "Stage10 pan sets manual_view")

    # 2. Interpolacion por node_id en eliminacion con 2 hijos (traslado de sucesor inorden)
    t = AVLTree()
    for v in [20.0, 10.0, 30.0, 25.0, 40.0]:
        t.insert(v)
    succ_id = t.query_node(25.0).node_id
    snap_before = t.capture_snapshot()
    rep_del = t.remove(20.0)
    _assert_true(rep_del.success and len(rep_del.steps) >= 2, "Stage10 remove 2 children steps")
    snap_after = rep_del.steps[len(rep_del.steps) - 1].nodes

    engine = TreeLayoutEngine()
    c_from = engine.compute_layout(snap_before, 960, 480)
    c_to = engine.compute_layout(snap_after, 960, 480)
    c_mid = AnimationController.interpolate_world_coords(c_from, c_to, 0.5)
    _assert_true(succ_id in c_from and succ_id in c_to and succ_id in c_mid, "Stage10 successor id tracked")
    expected_mid_x = 0.5 * (c_from[succ_id].world_x + c_to[succ_id].world_x)
    expected_mid_y = 0.5 * (c_from[succ_id].world_y + c_to[succ_id].world_y)
    _assert_true(
        abs(c_mid[succ_id].world_x - expected_mid_x) < 1e-6
        and abs(c_mid[succ_id].world_y - expected_mid_y) < 1e-6,
        "Stage10 linear interpolation midpoint",
    )

    # 3. Maquina de estados de AnimationController y bloqueo de controles CRUD
    app = AVLApp(skip_startup=True)
    app.withdraw()
    app.tree.insert(30.0)
    app.tree.insert(10.0)
    prev_snap = app.tree.capture_snapshot()
    rep_lr = app.tree.insert(20.0)  # Provoca rotacion doble LR
    app.anim_controller.start_playback(rep_lr, prev_snap)
    _assert_true(app.anim_controller.is_animating(), "Stage10 animating started")
    _assert_true(app._crud_widgets[2].cget("state") == "disabled", "Stage10 CRUD locked during animation")

    app.anim_controller.pause_playback()
    _assert_true(app.anim_controller.state == PlaybackState.PAUSED, "Stage10 paused")
    app.anim_controller.step_forward()
    _assert_true(app.anim_controller.is_animating(), "Stage10 step forward")
    # Verificar que hacer zoom estando pausado conserva el paso actual y no revierte al estado previo
    app.anim_controller.step_forward()
    step_nodes_before_zoom = set(app.current_world_coords.keys())
    app.camera.zoom_at(300.0, 200.0, 1.2)
    app.render_world_coords(app.current_world_coords)
    _assert_true(
        set(app.current_world_coords.keys()) == step_nodes_before_zoom,
        "Stage10 zoom preserves current animation step",
    )
    prev_idx = app.anim_controller.step_index
    if prev_idx > 0:
        app.anim_controller.step_backward()
        _assert_true(app.anim_controller.step_index == prev_idx - 1, "Stage10 step backward")
    app.anim_controller.skip_to_end()
    _assert_true(not app.anim_controller.is_animating(), "Stage10 skipped to idle")
    _assert_true(app._crud_widgets[2].cget("state") == "normal", "Stage10 CRUD unlocked after finish")
    app.fit_to_view()
    app.center_view()
    app.update()
    app._on_closing()

    print("[OK] Todas las pruebas de la Etapa 10 (Animaciones + Camara + Bloqueo) pasaron correctamente.")


def _parity_num_str(val):
    norm = normalize_double(val)
    if norm.is_integer() and abs(norm) < 1e15:
        s = str(int(norm))
    else:
        s = format(norm, ".17g")
    return s


def _print_parity_report(op_idx, rep):
    succ_flag = 0
    if rep.success:
        succ_flag = 1
    print(
        "OP "
        + str(op_idx)
        + " success="
        + str(succ_flag)
        + " final_rot="
        + rep.final_rotation
        + " steps="
        + str(len(rep.steps))
    )
    for st in rep.steps:
        print(
            "STEP "
            + str(op_idx)
            + " "
            + str(st.step_index)
            + " rot="
            + st.rotation_type
            + " unbal="
            + str(st.unbalanced_node_id)
            + " nodes="
            + str(len(st.nodes))
        )
        for sn in st.nodes:
            act_flag = 0
            if sn.active:
                act_flag = 1
            print(
                "SNODE "
                + str(op_idx)
                + " "
                + str(st.step_index)
                + " id="
                + str(sn.id)
                + " val="
                + _parity_num_str(sn.value)
                + " h="
                + str(sn.height)
                + " bf="
                + str(sn.balance_factor)
                + " active="
                + str(act_flag)
                + " parent="
                + str(sn.parent_id)
                + " left="
                + str(sn.left_id)
                + " right="
                + str(sn.right_id)
            )


def run_stage11_parity_dump():
    t = AVLTree()
    reps = []
    reps.append(t.insert(50.0))
    reps.append(t.insert(30.0))
    reps.append(t.insert(70.0))
    reps.append(t.insert(20.0))
    reps.append(t.insert(10.0))
    reps.append(t.insert(80.0))
    reps.append(t.insert(90.0))
    reps.append(t.insert(25.0))
    reps.append(t.insert(22.0))
    reps.append(t.insert(-50.0))
    reps.append(t.insert(-100.0))
    reps.append(t.insert(-20.0))
    reps.append(t.insert(3.141592653589793))
    reps.append(t.insert(10.123456789))
    reps.append(t.insert(10.123456788))
    reps.append(t.insert(-0.0))
    reps.append(t.insert(30.0))
    reps.append(t.remove(50.0))
    reps.append(t.remove(90.0))
    reps.append(t.modify(-20.0, -15.0))
    reps.append(t.modify(30.0, 30.0))
    reps.append(t.deactivate_subtree(70.0))
    reps.append(t.reactivate_subtree(70.0))
    reps.append(t.deactivate_node(25.0))

    k = 0
    while k < len(reps):
        _print_parity_report(k, reps[k])
        k = k + 1

    tmp_path = os.path.join(tempfile.gettempdir(), "paa_parity_tmp.json")
    sv_ok, _ = JsonPersistence.save_to_file(t, tmp_path)
    t.clear()
    ld_ok, _ = JsonPersistence.load_from_file(t, tmp_path)
    if os.path.exists(tmp_path):
        os.remove(tmp_path)

    q25 = t.query_node(25.0)
    ins100 = t.insert(100.0)
    persist_ok = sv_ok and ld_ok and q25.found and (not q25.active) and ins100.success
    p_flag = 0
    if persist_ok:
        p_flag = 1
    print(
        "OP 24 success="
        + str(p_flag)
        + " final_rot="
        + ins100.final_rotation
        + " steps="
        + str(len(ins100.steps))
    )
    for st in ins100.steps:
        print(
            "STEP 24 "
            + str(st.step_index)
            + " rot="
            + st.rotation_type
            + " unbal="
            + str(st.unbalanced_node_id)
            + " nodes="
            + str(len(st.nodes))
        )
        for sn in st.nodes:
            act_flag = 0
            if sn.active:
                act_flag = 1
            print(
                "SNODE 24 "
                + str(st.step_index)
                + " id="
                + str(sn.id)
                + " val="
                + _parity_num_str(sn.value)
                + " h="
                + str(sn.height)
                + " bf="
                + str(sn.balance_factor)
                + " active="
                + str(act_flag)
                + " parent="
                + str(sn.parent_id)
                + " left="
                + str(sn.left_id)
                + " right="
                + str(sn.right_id)
            )

    st = t.get_stats()
    inv_ok, _ = t.verify_avl_invariants()
    inv_flag = 0
    if inv_ok:
        inv_flag = 1
    print("NEXT_ID " + str(t.get_next_node_id()))
    print(
        "STATS total="
        + str(st.total_nodes)
        + " active="
        + str(st.active_nodes)
        + " inactive="
        + str(st.inactive_nodes)
        + " height="
        + str(st.height)
        + " balanced="
        + str(inv_flag)
    )

    pre = []
    for v in t.preorder():
        pre.append(_parity_num_str(v))
    in_ord = []
    for v in t.inorder():
        in_ord.append(_parity_num_str(v))
    post = []
    for v in t.postorder():
        post.append(_parity_num_str(v))

    print("PRE " + ",".join(pre))
    print("IN " + ",".join(in_ord))
    print("POST " + ",".join(post))

    snap = t.capture_snapshot()
    for node in snap:
        act_flag = 0
        if node.active:
            act_flag = 1
        print(
            "NODE id="
            + str(node.id)
            + " val="
            + _parity_num_str(node.value)
            + " h="
            + str(node.height)
            + " bf="
            + str(node.balance_factor)
            + " active="
            + str(act_flag)
        )


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--test-stage8":
        run_stage8_tests()
    elif len(sys.argv) > 1 and sys.argv[1] == "--test-stage9":
        run_stage9_tests()
    elif len(sys.argv) > 1 and sys.argv[1] == "--test-stage10":
        run_stage10_tests()
    elif len(sys.argv) > 1 and sys.argv[1] == "--parity-dump":
        run_stage11_parity_dump()
    else:
        app = AVLApp(skip_startup=False)
        app.mainloop()
