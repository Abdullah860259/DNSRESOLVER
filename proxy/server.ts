import dotenv from 'dotenv/config';
import express, { type Request, type Response } from 'express';
import { logger } from './middleware/logger.js';
import redis from './redis/redisClient.js';
import { rateLimiter } from './middleware/ratelimiter.js';
import cors from 'cors';

const app = express();

const PORT = process.env.PORT || 3000;

if(process.env.FRONTEND_URL) {
    console.log(`Frontend URL is set to: ${process.env.FRONTEND_URL}`);
}

app.use(cors({
    origin:[process.env.FRONTEND_URL || 'http://localhost:5173'],
    methods: ['GET', 'POST']
}));

app.use(express.json());
app.use(logger);
app.use(rateLimiter)

app.get('/health', (req: Request, res: Response) => {
    res.json({ status: 'ok' });
});

app.get('/resolve', async (req: Request, res: Response) => {
    const domain = req.query.domain as string;
    const rediskey = `domain:${domain}`;
    if (!domain) {
        return res.status(400).json({ error: 'Domain query parameter is required' });
    }
    const ip = await redis.get(rediskey);
    if (ip) {
        console.log(`Cache hit for domain: ${domain}, IP: ${ip}`);
        return res.json({ domain, ip });
    }
    console.log('Resolving domain:', domain);
    res.json({ message: 'Hello World!' });
});


app.listen(PORT, () => {
    console.log(`Server is running on port ${PORT}`);
})