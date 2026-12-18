use std::collections::HashMap;

struct Session {
    user_id: String,
    expires_at: u64,
}

struct SessionStore {
    sessions: HashMap<String, Session>,
}

impl SessionStore {
    fn new() -> Self {
        Self { sessions: HashMap::new() }
    }

    fn count(&self) -> usize {
        self.sessions.len()
    }
}

fn main() {
    let store = SessionStore::new();
    println!("GAMBIT security service foundation ready.");
    println!("Active sessions: {}", store.count());
    println!("Production token signing and password verification still need implementation.");
}
