import json
import boto3
import time
from decimal import Decimal

dynamodb = boto3.resource('dynamodb')
table = dynamodb.Table('riego_data')

def lambda_handler(event, context):
    
    try:
        item = {
            'thing_name': event.get('thing_name'),
            'timestamp': Decimal(str(event.get('timestamp'))),
            'bomba': event.get('bomba', 'null'),
            'humedad_actual': Decimal(str(event.get('humedad_actual', 0)))
        }

        table.put_item(Item=item)

        return {
            "statusCode": 200,
            "body": "OK"
        }

    except Exception as e:
        return {
            "statusCode": 500,
            "body": str(e)
        }