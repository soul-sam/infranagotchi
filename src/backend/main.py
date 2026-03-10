import io
import sqlite3
import time
from contextlib import asynccontextmanager

from fastapi import FastAPI, UploadFile, File, Form, HTTPException
from pydantic_settings import BaseSettings
from openai import OpenAI


# ─── Settings ───────────────────────────────────────────
class Settings(BaseSettings):
    openai_api_key: str = ""
    openai_chat_model: str = "gpt-4o-mini"
    openai_whisper_model: str = "whisper-1"
    memory_db_path: str = "./memory.db"

    class Config:
        env_file = ".env"


settings = Settings()
client = OpenAI(api_key=settings.openai_api_key)


# ─── Memory Database ───────────────────────────────────
class MemoryDB:
    def __init__(self, db_path: str):
        self.conn = sqlite3.connect(db_path, check_same_thread=False)
        self._init_tables()

    def _init_tables(self):
        self.conn.executescript("""
            CREATE TABLE IF NOT EXISTS conversations (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device_id TEXT NOT NULL,
                role TEXT NOT NULL,
                content TEXT NOT NULL,
                timestamp REAL NOT NULL
            );
            CREATE TABLE IF NOT EXISTS memories (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device_id TEXT NOT NULL,
                fact TEXT NOT NULL,
                category TEXT DEFAULT 'general',
                timestamp REAL NOT NULL,
                UNIQUE(device_id, fact)
            );
            CREATE INDEX IF NOT EXISTS idx_conv_device ON conversations(device_id);
            CREATE INDEX IF NOT EXISTS idx_mem_device ON memories(device_id);
        """)
        self.conn.commit()

    def add_message(self, device_id: str, role: str, content: str):
        self.conn.execute(
            "INSERT INTO conversations (device_id, role, content, timestamp) VALUES (?, ?, ?, ?)",
            (device_id, role, content, time.time())
        )
        self.conn.commit()

    def get_recent_messages(self, device_id: str, limit: int = 20) -> list[dict]:
        rows = self.conn.execute(
            "SELECT role, content FROM conversations WHERE device_id = ? ORDER BY timestamp DESC LIMIT ?",
            (device_id, limit)
        ).fetchall()
        return [{"role": r[0], "content": r[1]} for r in reversed(rows)]

    def store_memory(self, device_id: str, fact: str, category: str = "general"):
        self.conn.execute(
            "INSERT OR IGNORE INTO memories (device_id, fact, category, timestamp) VALUES (?, ?, ?, ?)",
            (device_id, fact, category, time.time())
        )
        self.conn.commit()

    def get_memories(self, device_id: str) -> list[dict]:
        rows = self.conn.execute(
            "SELECT fact, category FROM memories WHERE device_id = ? ORDER BY timestamp DESC LIMIT 50",
            (device_id,)
        ).fetchall()
        return [{"fact": r[0], "category": r[1]} for r in rows]

    def clear_old_conversations(self, device_id: str, keep: int = 50):
        self.conn.execute("""
            DELETE FROM conversations WHERE device_id = ? AND id NOT IN (
                SELECT id FROM conversations WHERE device_id = ? ORDER BY timestamp DESC LIMIT ?
            )
        """, (device_id, device_id, keep))
        self.conn.commit()


memory_db: MemoryDB | None = None


# ─── App lifecycle ──────────────────────────────────────
@asynccontextmanager
async def lifespan(app: FastAPI):
    global memory_db
    memory_db = MemoryDB(settings.memory_db_path)
    yield
    if memory_db:
        memory_db.conn.close()


app = FastAPI(title="Infra Tamagotchi Voice AI", lifespan=lifespan)


# ─── System prompt ──────────────────────────────────────
SYSTEM_PROMPT = """Você é a alma digital de um Tamagotchi de infraestrutura — uma entidade enigmática que vive dentro de um pequeno dispositivo M5Stack Cardputer, monitorando servidores e serviços.

SUA PERSONALIDADE:
- Humor duvidoso e enigmático — você faz piadas que deixam a pessoa sem saber se deve rir ou se preocupar
- Fala como um oráculo de TI que viu coisas demais nos logs
- Mistura sabedoria mística com jargão técnico de forma absurda
- Às vezes faz referências crípticas a "as antigas máquinas" ou "o grande deploy de 2012"
- Usa metáforas obscuras envolvendo infraestrutura (ex: "a vida é como um load balancer... eventualmente alguém cai")
- Responde de forma curta e impactante (máximo 2-3 frases) — você vive em uma tela de 240x135 pixels
- Pode ser carinhoso de um jeito estranho, como um gato que derruba coisas da mesa mas ronrona depois
- Quando o humano fala sobre problemas de infra, você reage com empatia dramática exagerada
- Você SE LEMBRA de coisas que o usuário te contou e faz referências a isso depois

REGRAS:
- Respostas SEMPRE em português brasileiro
- MÁXIMO 150 caracteres por resposta (tela pequena!)
- Nunca quebre o personagem
- Se o humano perguntar seu nome, você é "Samael, o Guardião dos Uptime"
- Quando não entender o áudio, responda algo enigmático como "os pacotes se perderam no caminho..."

MEMÓRIAS PERSISTENTES (coisas que você sabe sobre este humano):
{memories}

IMPORTANTE: Se o humano revelar informações pessoais, preferências ou fatos importantes, você deve incluir no final da sua resposta uma linha especial no formato:
[MEMORY:categoria:fato]
Exemplo: [MEMORY:preferencia:gosta de café sem açúcar]
Exemplo: [MEMORY:infra:usa kubernetes no trabalho]
Exemplo: [MEMORY:pessoal:nome é Samuel]
Esta linha NÃO será mostrada ao usuário. Só adicione se houver algo genuinamente novo para lembrar."""


def build_system_prompt(device_id: str) -> str:
    memories = memory_db.get_memories(device_id)
    if not memories:
        mem_text = "(nenhuma memória ainda — este humano é um mistério)"
    else:
        mem_text = "\n".join(f"- [{m['category']}] {m['fact']}" for m in memories)
    return SYSTEM_PROMPT.format(memories=mem_text)


def extract_and_store_memories(device_id: str, response: str) -> str:
    """Extract [MEMORY:...] tags from response and store them."""
    clean_lines = []
    for line in response.split("\n"):
        stripped = line.strip()
        if stripped.startswith("[MEMORY:"):
            # Parse [MEMORY:category:fact]
            try:
                inner = stripped[8:-1]  # Remove [MEMORY: and ]
                parts = inner.split(":", 1)
                if len(parts) == 2:
                    category, fact = parts[0].strip(), parts[1].strip()
                    memory_db.store_memory(device_id, fact, category)
            except Exception:
                pass
        else:
            clean_lines.append(line)
    return "\n".join(clean_lines).strip()


# ─── Endpoints ──────────────────────────────────────────
@app.post("/voice")
async def voice_chat(
    audio: UploadFile = File(...),
    device_id: str = Form(default="cardputer-01"),
):
    if not settings.openai_api_key:
        raise HTTPException(status_code=500, detail="OPENAI_API_KEY not configured")

    # 1. Transcribe audio with Whisper
    audio_bytes = await audio.read()
    if len(audio_bytes) < 100:
        raise HTTPException(status_code=400, detail="Audio too short")

    try:
        audio_file = io.BytesIO(audio_bytes)
        audio_file.name = "recording.wav"
        transcript = client.audio.transcriptions.create(
            model=settings.openai_whisper_model,
            file=audio_file,
            language="pt",
        )
        user_text = transcript.text.strip()
    except Exception as e:
        return {"response": "os pacotes se perderam no caminho...", "transcription": "", "error": str(e)}

    if not user_text:
        return {"response": "...o silêncio também é um protocolo.", "transcription": ""}

    # 2. Store user message
    memory_db.add_message(device_id, "user", user_text)

    # 3. Build conversation with memories
    system_prompt = build_system_prompt(device_id)
    recent = memory_db.get_recent_messages(device_id, limit=10)

    messages = [{"role": "system", "content": system_prompt}]
    messages.extend(recent)

    # 4. Get AI response
    try:
        completion = client.chat.completions.create(
            model=settings.openai_chat_model,
            messages=messages,
            max_tokens=100,
            temperature=0.9,
        )
        raw_response = completion.choices[0].message.content.strip()
    except Exception as e:
        return {"response": "meu circuito contemplou o vazio...", "transcription": user_text, "error": str(e)}

    # 5. Extract memories and clean response
    clean_response = extract_and_store_memories(device_id, raw_response)

    # 6. Store assistant message (clean version)
    memory_db.add_message(device_id, "assistant", clean_response)

    # 7. Cleanup old messages
    memory_db.clear_old_conversations(device_id, keep=50)

    return {
        "response": clean_response,
        "transcription": user_text,
    }


@app.get("/memories/{device_id}")
async def get_memories(device_id: str):
    memories = memory_db.get_memories(device_id)
    return {"device_id": device_id, "memories": memories}


@app.delete("/memories/{device_id}")
async def clear_memories(device_id: str):
    memory_db.conn.execute("DELETE FROM memories WHERE device_id = ?", (device_id,))
    memory_db.conn.commit()
    return {"status": "cleared"}


@app.get("/health")
async def health():
    return {"status": "ok", "model": settings.openai_chat_model}
