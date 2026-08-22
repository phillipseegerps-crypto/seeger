
import streamlit as st
import pandas as pd
import hashlib

# ---------- EINFACHER PASSWORTSCHUTZ ----------
def check_password():
    def password_entered():
        if hashlib.sha256(st.session_state["password"].encode()).hexdigest() == st.secrets["dashboard_password_hash"]:
            st.session_state["password_correct"] = True
            del st.session_state["password"]
        else:
            st.session_state["password_correct"] = False

    if "password_correct" not in st.session_state:
        st.text_input("Passwort", type="password", on_change=password_entered, key="password")
        return False
    elif not st.session_state["password_correct"]:
        st.text_input("Passwort", type="password", on_change=password_entered, key="password")
        st.error("Falsches Passwort")
        return False
    else:
        return True

if not check_password():
    st.stop()

# ---------- DASHBOARD ----------
st.set_page_config(page_title="Subagent Control Dashboard", layout="wide")
st.title("Subagent Control Dashboard")

# Beispieldaten - spaeter durch echte Daten ersetzen
subagents = pd.DataFrame([
    {"name": "Comment Video Agent", "invested": 120, "revenue": 180, "status": "green"},
    {"name": "Praxistakt Agent", "invested": 90, "revenue": 95, "status": "yellow"},
])
subagents["margin"] = ((subagents["revenue"] - subagents["invested"]) / subagents["invested"] * 100).round(1)

total_invested = subagents["invested"].sum()
total_revenue = subagents["revenue"].sum()
overall_margin = round((total_revenue - total_invested) / total_invested * 100, 1)

col1, col2, col3 = st.columns(3)
col1.metric("Gesamt Investiert", f"{total_invested} Euro")
col2.metric("Gesamt Einnahmen", f"{total_revenue} Euro")
col3.metric("Gesamt Marge", f"{overall_margin} Prozent")

st.divider()

cols = st.columns(4)
color_map = {"green": "🟢", "yellow": "🟡", "red": "🔴"}

for i, row in subagents.iterrows():
    with cols[i % 4]:
        st.subheader(row["name"])
        st.write(f"{color_map[row['status']]} Status")
        st.metric("Einnahmen", f"{row['revenue']} Euro")
        st.metric("Kosten", f"{row['invested']} Euro")
        st.metric("Marge", f"{row['margin']} Prozent")
        with st.expander("Mehr Details"):
            st.write("Verlauf und letzte Aktivitaeten folgen hier, sobald echte Daten angebunden sind.")
