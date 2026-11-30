// Sends generated lab commentary to the Telegram channel.
export async function sendTelegramMessage(
    message: string
): Promise<number> {

    // Retrieve credentials securely from Supabase secrets.
    const botToken = Deno.env.get("TELEGRAM_BOT_TOKEN");
    const chatId = Deno.env.get("TELEGRAM_CHAT_ID");

    // Ensure the required configuration is available.
    if (!botToken || !chatId) {
        throw new Error("Telegram credentials are missing.");
    }

    const url =
        `https://api.telegram.org/bot${botToken}/sendMessage`;

    // Send the commentary through the Telegram Bot API.
    const response = await fetch(url, {
        method: "POST",
        headers: {
            "Content-Type": "application/json"
        },
        body: JSON.stringify({
            chat_id: chatId,
            text: message
        }),
        signal: AbortSignal.timeout(10000)
    }).catch(() => {
        throw new Error("Unable to connect to Telegram.");
    });

    const result = await response.json();

    // Check whether Telegram successfully delivered the message.
    if (!response.ok || !result.ok) {
        throw new Error(
            `Telegram delivery failed (HTTP ${response.status}).`
        );
    }

    // Return the message ID for delivery tracking.
    return result.result.message_id;
}